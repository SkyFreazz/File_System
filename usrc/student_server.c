
// INCLUDES
/* user defined library for sending and receiving packets */
#include "../uinclude/communication.h"

/* for printf,...*/
#include <stdio.h>
#include <stdlib.h>
/* to modify SIGPIPE signal handling, as default behaviour makes
 * the program exit when trying to write to a closed socket. 
 * We don't want this.
 */
#include <signal.h>

#include <string.h>



void student_server(int channel, int argc, char *argv[]) {
    // Writing to a closed socket causes a SIGPIPE signal, which makes 
    // the program exit. The following line inhibits this default behaviour.
    // Then, these problematic writes will simply return -1, put the EPIPE
    // in errno, and not cause an exit. 
    // (cf the line with "EPIPE" in send_pkt in usrc/communication.c).
    signal(SIGPIPE, SIG_IGN);

    //starting args
    for (int i=0;i<argc;i++) {
        if (argv[i][0] == '-') {
            if (strcmp(argv[i], "-quotasize") == 0) {
                int quotasize = atoi(argv[i+1]);
                printf("using a maximum number of %d bytes\n", quotasize);
            }
            else if (strcmp(argv[i], "-quotanumber") == 0) {
                int quotanumber = atoi(argv[i+1]);
                printf("using %d files maximum\n", quotanumber);
            }
            else if (strcmp(argv[i], "-directory") == 0) {
                char *dir = argv[i+1];
                printf("using %s directory\n", dir);
            }
            else {
                fprintf(stderr,"Unknown option %s\n", argv[i]);
            }
        }
    }

    struct edpkt cmd;
    int err;
    while (1) {
        // get the command from user, exit if it fails
        printf(" -- wait a packet (^C to exit) --\n");
        // get the packet
        err = recv_pkt(channel, &cmd);
        if (err != 1) {
            //handle error
            printf("error: %d\n", err);
            break;
        }
        else { 
            printf("Command: %d\n", cmd.cmd);
            printf("Data Size: %hu\n", cmd.datasize);
            printf("Option 1: %s\n", cmd.option1);
            printf("Option 2: %u\n", *(unsigned int *)cmd.option2);       
            printf("Data: %s\n", cmd.data);
            switch (cmd.cmd)
            {
            case 1:
                printf("put command\n");
                struct edpkt response;
                response.cmd = 0;
                response.datasize = 0;
                send_pkt(channel, response);
                break;
            case 2:
                printf("rm command\n");
                break;
            case 3:
                printf("get command\n");
                break;
            case 4:
                printf("ls command\n");
                break;
            case 5:
                printf("cat command\n");
                break;
            case 6:
                printf("cp command\n");
                break;

            default:
                break;
            }
        }
        
    }
        
    

}

