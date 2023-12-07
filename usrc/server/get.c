#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#include "../../uinclude/server/cipher.h"
#include "../../uinclude/communication.h"

int get(int channel, struct edpkt cmd){
    struct edpkt response;
    response.cmd=3;
    char *filename=cmd.option1;
    memcpy(response.option1,filename,strlen(filename)+1);

    int f = encode_open(filename, O_RDONLY); // open the file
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
    
    unsigned int filesize=lseek(f,0,SEEK_END); // size of our file
    memcpy(response.option2,&filesize,sizeof(unsigned int));
    lseek(f,0,SEEK_SET); // reset the cursor for file
    int datasize;

    // send packet
    while ((datasize=read(f,response.data,4027)) > 0){ 
        response.datasize=datasize;
        send_pkt(channel,response);
    }
    encode_close(f, filename);
    return 0;
}