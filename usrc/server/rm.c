#include <stdio.h>
#include <errno.h>
#include <fcntl.h> 
#include <unistd.h> 

#include "../../uinclude/communication.h"
#include "../../uinclude/server/cipher.h"



extern unsigned long quotasize;
extern unsigned long quotanumber;
extern unsigned long dirsize;
extern unsigned long dirnumber;

int rm(int channel, struct edpkt cmd){
    struct edpkt response;
    response.datasize = 0;

    int f = encode_open(cmd.option1, O_RDONLY); // open the file
    if (f == -1) {
        if (errno == ENOENT)  {
            response.cmd = -2;
            send_pkt(channel, response);
            fprintf(stderr,"file %s not found\n", cmd.option1);
            return 1;
        }
        else {
            response.cmd = -4;
            send_pkt(channel, response);
            fprintf(stderr,"error: %d", errno);
            return 0;
        }
    }

    int filesize = lseek(f, 0, SEEK_END); // size of file
    encode_close(f, cmd.option1);

    if (remove(cmd.option1)==0){ 
        printf("The file %s has been successfully deleted",cmd.option1);
        response.cmd=0;
        dirnumber-=1; // We have one more place for a file
        dirsize-=filesize; // We retake the size of our last file
    }
    else{
        fprintf(stderr, "Command fails");
        response.cmd=-4;
    }
    
    send_pkt(channel, response);
    return 0;
}