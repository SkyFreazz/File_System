#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h> 
#include <unistd.h> 
#include <string.h>

#include "../../uinclude/communication.h"


extern unsigned long quotasize;
extern unsigned long quotanumber;
extern unsigned long dirsize;
extern unsigned long dirnumber;

int cat_server(int channel, struct edpkt cmd) {
    struct edpkt response;
    response.datasize = 0;

    char *filename = cmd.option1;
    unsigned int n = *(unsigned int*)cmd.option2;

    int f = open(filename, O_RDONLY);
    if (f == -1) {
        if (errno == ENOENT) {
            response.cmd = -2;
            send_pkt(channel, response);
            return 1;
        }
        else {
            response.cmd = -4;
            send_pkt(channel, response);
            fprintf(stderr,"error: %d", errno);
            return 0;
        }
        
    }
    //number of lines read
    unsigned int rl = 0;

    //number of bytes that needs to be send
    unsigned int nb = 0;

    //buffer of 4096 bytes to store the content of the file
    char *buf = malloc(4096 * sizeof(char)); 
    int nread;
    while((nread = read(f, buf, 4096)) > 0) {
        for (int i=0;i<nread;i++) {
            if (buf[i] == '\n') {
                rl+=1;
            }
            if (rl >= n) {
                //rl has reached n, we need to exit the loop
                nb+=i+1;
                goto end; 
            }

        }
        nb+=nread; 
    }
    end:
    unsigned int np = nb/4027 + 1; //number of packets to send
    response.cmd = 5;

    //put the number of packets in the option1 field of the response
    memcpy(response.option1, &np, sizeof(unsigned int)); 

    //put the cursor back at the start of the file as we already read its content above
    lseek(f, 0, SEEK_SET); 
    unsigned int sent_bytes=0;
    errno = 0;

    //number of packets sent
    int sp = 0;
    int toread;
    while (sp < np) {
        toread = sp == np-1 ? nb%4027 : 4027;
        nread = read(f, buf, toread);
        while (nread < toread) {
            nread += read(f, buf+nread, toread-nread);
            if (errno != 0) {
                break;
            }
        }
        if (errno != 0) {
            response.datasize = 0;
            response.cmd = -4;
            send_pkt(channel, response);
            return 0;
        }
        response.datasize = nread;
        memcpy(response.data, buf, nread);
        send_pkt(channel, response);
        sent_bytes += nread;
        sp += 1;
    }
    free(buf);
    close(f);
    return 1;
}