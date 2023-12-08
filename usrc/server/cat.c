#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h> 
#include <unistd.h> 
#include <string.h>

#include "../../uinclude/communication.h"


int cat_server(int channel, struct edpkt cmd) {
    struct edpkt response;
    response.datasize = 0;

    char *filename = cmd.option1;

    //n contains the number of lines to send
    unsigned int n = *(unsigned int*)cmd.option2;

    //open the file to read
    int f = open(filename, O_RDONLY);
    if (f == -1) {
        if (errno == ENOENT) {
            //check if the file exist
            response.cmd = -2;
            send_pkt(channel, response);
            fprintf(stderr, "file %s not found", filename);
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

    /*this block of code is used to determine the number of packets needed*/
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
    free(buf);
    unsigned int np = nb/4027 ; //number of packets to send
    //check if we need a last packet
    if (nb%4027 != 0) {
        np += 1;
    }
    response.cmd = 5;

    //put the number of packets in the option1 field of the response
    memcpy(response.option1, &np, sizeof(unsigned int)); 

    //put the cursor back at the start of the file as we already read its content above
    lseek(f, 0, SEEK_SET); 
    unsigned int sent_bytes=0;
    errno = 0;

    //using response.data as a buffer
    char *data = response.data;
    //number of packets sent
    int sp = 0;
    int toread;
    while (sp < np) {
        toread = sp == np-1 ? nb%4027 : 4027; //number of bytes to read
        nread = read(f, data, toread);
        //the while loop ensure we read toread bytes
        while (nread < toread) {
            nread += read(f, data+nread, toread-nread);
            if (errno != 0) {
                break;
            }
        }
        if (errno != 0) {
            response.datasize = 0;
            response.cmd = -4;
            send_pkt(channel, response);
            fprintf(stderr,"error during read: %d", errno);
            return 0;
        }
        response.datasize = nread;
        send_pkt(channel, response);
        sent_bytes += nread;
        sp += 1;
    }
    close(f);
    return 1;
}