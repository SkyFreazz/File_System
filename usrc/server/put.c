#include <stdio.h>
#include <fcntl.h> 
#include <unistd.h> 

#include "../../uinclude/communication.h"
#include "../../uinclude/server/cipher.h"

extern unsigned long quotasize;
extern unsigned long quotanumber;
extern unsigned long dirsize;
extern unsigned long dirnumber;


int write_until_amount(char *buf, int amount_to_write, int f) {
    int amount_written = 0;
    while (amount_written < amount_to_write) {
        amount_written += write(f, buf+amount_written, amount_to_write-amount_written);
    }
    return 1;
}

int put_server(int channel, struct edpkt cmd) {
    printf("put command\n");

    struct edpkt response;
    response.datasize = 0;

    int filesize = *(unsigned int*)cmd.option2;
    char *filename = cmd.option1;

    //handle quotasize
    if (dirsize+filesize > quotasize) {
        response.cmd = -5;
        send_pkt(channel, response);
        return 1;
    }
    //handle quotanumber
    if (dirnumber+1 > quotanumber) {
        response.cmd = -5;
        send_pkt(channel, response);
        return 1;
    }
    dirnumber += 1;
    dirsize += filesize;

    int f;
    if ((f = encode_open(filename, O_RDONLY)) != -1) {
        //file already exist
        encode_close(f, filename);
        response.cmd = -3;
        send_pkt(channel, response);
        return 1;
    }
    f = encode_open(filename, O_WRONLY | O_CREAT);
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
                encode_close(f, filename);
                remove(filename);
                if (err == -2) {
                    response.cmd = -1;
                    send_pkt(channel, response);
                }
                else if (err == -1) {
                    response.cmd = -4;
                    send_pkt(channel, response);
                }
                return 1;
            }
            //ABORT
            if (cmd.cmd == -4) {
                encode_close(f, filename);
                remove(filename);
                return 1;
            }
            write_until_amount(pkt.data, pkt.datasize, f);
            amount_written += pkt.datasize;
            //handle errors
        }
        response.cmd = 0;     
    }
    encode_close(f, filename);
    send_pkt(channel, response);
    return 1;
}
