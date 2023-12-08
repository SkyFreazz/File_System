#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h> 
#include <unistd.h> 

#include "../../uinclude/communication.h"


extern unsigned long quotasize;
extern unsigned long quotanumber;
extern unsigned long dirsize;
extern unsigned long dirnumber;

int cp_server(int channel, struct edpkt cmd) {
    struct edpkt response;
    response.datasize = 0;

    char *oldfilename = cmd.option1;
    char *newfilename = cmd.option2;
    int fo = open(oldfilename, O_RDONLY);
    if (fo == -1) {
        if (errno == ENOENT)  {
            response.cmd = -2;
            send_pkt(channel, response);
            fprintf(stderr,"file %s not found\n", oldfilename);
            return 1;
        }
        else {
            response.cmd = -4;
            send_pkt(channel, response);
            fprintf(stderr,"error: %d/n", errno);
            return 0;
        }
    }

    int filesize = lseek(fo, 0, SEEK_END);
    lseek(fo, 0, SEEK_SET);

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
    

    int fn;
    if ((fn = open(newfilename, O_RDONLY)) != -1) {
        close(fn);
        response.cmd = -3;
        send_pkt(channel, response);
        fprintf(stderr, "The file %s already exists", newfilename);
        return 1;
    }
    fn = open(newfilename, O_WRONLY | O_CREAT, 0666);
    if (fo == -1) {
        response.cmd = -4;
        send_pkt(channel, response);
        fprintf(stderr,"error: %d", errno);
        return 0;
    }

    char *buf = malloc(4096 * sizeof(char));
    int written = 0;
    int amount_read;
    while ((amount_read = read(fo, buf, 4096)) > 0) {        
        char *wrptr = buf;     
        while (amount_read > 0) {
            written = write(fn, wrptr, amount_read);
            if (written >= 0) {
                wrptr += written;
                amount_read -= written;
            }
        }
    }
    dirnumber += 1;
    dirsize += filesize;
    free(buf);
    close(fo);
    close(fn);
    response.cmd = 0;
    send_pkt(channel, response);
    return 1;
}