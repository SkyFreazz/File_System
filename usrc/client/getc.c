// INCLUDES
/* to use the provided parse_commandline function. */
#include "../../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>
#include <fcntl.h> 
#include <unistd.h> 
#include "../../uinclude/communication.h"

int write_until_amount(char *buf, int amount_to_write, int f) {
    int amount_written = 0;
    while (amount_written < amount_to_write) {
        amount_written += write(f, buf+amount_written, amount_to_write-amount_written);
    }
    return 1;
}

int get_client (int channel, usercommand ucmd){
    struct edpkt tosend;
    tosend.cmd = 3;
    tosend.datasize = 0;
    memcpy(tosend.option1, ucmd.param1, strlen(ucmd.param1)+1);
    send_pkt(channel, tosend);
    struct edpkt r;
    recv_pkt(channel, &r);

    if (r.cmd < 0){
        // if there is an error
        return r.cmd;
    }

    int filesize = *(unsigned int*)r.option2;
    char *filename = ucmd.param2;
    int f;

    if ((f = open(filename, O_RDONLY)) != -1) {
        //file already exist
        close(f);
        return -3;
    }

    f = open(filename, O_WRONLY | O_CREAT, 0777);
    if (filesize <= 4027) {
        //handle one packet file
        write_until_amount(r.data, filesize, f);
    }
    else {
        //handle multipackets file
        write_until_amount(r.data, r.datasize, f);
        int amount_written = r.datasize;
        int err;
        while(amount_written < filesize) {
            err = recv_pkt(channel, &r);
            if (err != 1) {
                close(f);
                remove(filename);
                if (err == -2) {
                    return -1;
                }
                else if (err == -1) {
                    return -4;
                }
                return 1;
            }
            //ABORT
            if (r.cmd == -4) {
                close(f);
                remove(filename);
                return 1;
            }
            write_until_amount(r.data, r.datasize, f);
            amount_written += r.datasize;
            //handle errors
        }
    }
    close(f);
    return 1;
}