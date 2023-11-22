
// INCLUDES
/* user defined library for sending and receiving packets */
#include "../uinclude/communication.h"

#include "../uinclude/server/put.h"
#include "../uinclude/server/rm.h"
#include "../uinclude/server/cp.h"
#include "../uinclude/server/cat.h"
#include "../uinclude/server/ls.h"
#include "../uinclude/server/get.h"

/* for printf,...*/
#include <stdio.h>
#include <stdlib.h>
/* to modify SIGPIPE signal handling, as default behaviour makes
 * the program exit when trying to write to a closed socket. 
 * We don't want this.
 */
#include <signal.h>

#include <string.h>
#include <linux/limits.h>
#include <limits.h>

#include <sys/types.h>
#include <sys/stat.h>

#include <dirent.h> 

// for chdir
#include <unistd.h> 
#include <fcntl.h> 


unsigned long quotasize = ULONG_MAX;
unsigned long quotanumber = ULONG_MAX;

//contain the current size of the directory
unsigned long dirsize = 0;
//contain the current number of files in the directory
unsigned long dirnumber = 0;

int isDir(const char* fileName)
{
    struct stat path;

    stat(fileName, &path);

    return !S_ISREG(path.st_mode);
}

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
                quotasize = atol(argv[i+1]);
                printf("using a maximum number of %lu bytes\n", quotasize);
            }
            else if (strcmp(argv[i], "-quotanumber") == 0) {
                quotanumber = atol(argv[i+1]);
                printf("using %lu files maximum\n", quotanumber);
            }
            else if (strcmp(argv[i], "-directory") == 0) {
                char *dir = argv[i+1];
                if (!isDir(dir)) {
                    fprintf(stderr, "%s is not a directory\n", dir);
                    exit(0);
                }
                printf("using %s directory\n", dir);
                chdir(dir);
            }
            else {
                fprintf(stderr,"Unknown option %s\n", argv[i]);
                exit(0);
            }
        }
    }

    //calculate dirsize and dirnumber
    unsigned long filesize;
    dirsize = 0;
    dirnumber = 0;
    int f;
    DIR *d;
    struct dirent *dirs;
    d = opendir(".");
    if (d) {
        while ((dirs = readdir(d)) != NULL) {
            if (!isDir(dirs->d_name)) {
                dirnumber += 1;
                f = open(dirs->d_name, O_RDONLY);
                filesize = lseek(f, 0, SEEK_END); // seek to end of file
                dirsize += filesize;
                close(f);
            }
        }
        closedir(d);
    }
    printf("dirsize: %lu\n", dirsize);
    printf("dirnumber: %lu\n", dirnumber);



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
            if (err == -2) {
                struct edpkt response;
                response.datasize = 0;
                response.cmd = -1;
                send_pkt(channel, response);
            }
            break;
        }
        else { 
            //printf("Command: %d\n", cmd.cmd);
            //printf("Data Size: %hu\n", cmd.datasize);
            //printf("Option 1: %s\n", cmd.option1);
            //printf("Option 2: %u\n", *(unsigned int *)cmd.option2);       
            //printf("Data: %s\n", cmd.data);
            switch (cmd.cmd)
            {
            case 1:
                printf("put command\n");
                err = put_server(channel, cmd);
                break;
            case 2:
                printf("rm command\n");
                err = rm(channel, cmd);
                break;
            case 3:
                printf("get command\n");
                err = get(channel,cmd);
                break;
            case 4:
                printf("ls command\n");
                err = ls(channel,cmd);
                break;
            case 5:
                printf("cat command\n");
                err = cat_server(channel, cmd);
                break;
            case 6:
                printf("cp command\n");
                err = cp_server(channel, cmd);
                break;

            default:
                break;
            }
        }
        
    }
        
    

}

