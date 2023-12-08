#include <stdio.h>
#include <fcntl.h> 
#include <unistd.h> 
#include <errno.h>

#include "../../uinclude/communication.h"

extern unsigned long quotasize;
extern unsigned long quotanumber;
extern unsigned long dirsize;
extern unsigned long dirnumber;


int write_until_amount(char *buf, int amount_to_write, int f) {
    int amount_written = 0;
    int written;
    while (amount_written < amount_to_write) {
        written = write(f, buf+amount_written, amount_to_write-amount_written);
        if (written <= 0) {
            fprintf(stderr, "error %d during write", errno);
            return written;
        }
        amount_written += written;
    }
    return 1;
}

int put_server(int channel, struct edpkt cmd) {

    struct edpkt response;
    response.datasize = 0;

    int filesize = *(unsigned int*)cmd.option2;
    char *filename = cmd.option1;

    //handle quotasize
    if (dirsize+filesize > quotasize) {
        response.cmd = -5;
        send_pkt(channel, response);
        fprintf(stderr, "quota exceeded");
        return 1;
    }
    //handle quotanumber
    if (dirnumber+1 > quotanumber) {
        response.cmd = -5;
        send_pkt(channel, response);
        fprintf(stderr, "quota exceeded");
        return 1;
    }
    dirnumber += 1;
    dirsize += filesize;

    int f;
    if ((f = open(filename, O_RDONLY)) != -1) {
        //file already exist
        close(f);
        response.cmd = -3;
        send_pkt(channel, response);
        fprintf(stderr, "The file %s already exists", filename);
        return 1;
    }
    f = open(filename, O_WRONLY | O_CREAT, 0666);
    if (filesize <= 4027) {
        //handle one packet file
        write_until_amount(cmd.data, filesize, f);
        response.cmd=0;
    }
    else {
        //handle multipackets file
        write_until_amount(cmd.data, cmd.datasize, f);
        int amount_written = cmd.datasize;
        response.cmd=0;
        response.datasize=0;
        send_pkt(channel, response);
        struct edpkt pkt;
        int err;
        while(amount_written < filesize) {
            err = recv_pkt(channel, &pkt);
            if (err != 1) {
                close(f);
                remove(filename);
                if (err == -7) {
                    response.cmd = -1;
                    fprintf(stderr, "RESP error from recv_pkt");
                    send_pkt(channel, response);
                }
                else {
                    response.cmd = -4;
                    fprintf(stderr, "error %d from recv_pkt", err);
                    send_pkt(channel, response);
                }
                return 1;
            }
            //ABORT
            if (cmd.cmd == -4) {
                close(f);
                remove(filename);
                fprintf(stderr, "ABORT from client");
                return 1;
            }
            write_until_amount(pkt.data, pkt.datasize, f);
            amount_written += pkt.datasize;
        }
        response.cmd = 0;     
    }
    close(f);
    send_pkt(channel, response);
    return 1;
}
