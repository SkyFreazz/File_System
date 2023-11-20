// INCLUDES
/* to use the provided parse_commandline function. */
#include "../../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>

int put_client (int channel, usercommand ucmd){
    struct edpkt pkt;
    pkt.cmd = ucmd.cmd;

    //procedure to open the file

    const int SIZE = 4027;
    int in_fd;
    int reader;

    if ( (in_fd = open(ucmd.param1, O_RDONLY | O_SYNC, 00644)) < 0) {
        printf("Could not open the file %s\n", ucmd.param1);
        return 0;
    }


    int size = lseek(in_fd, 0, SEEK_END);
    lseek(in_fd, 0, SEEK_SET);
    printf("size : %d\n", size);

    if (size <= SIZE){ // we can just send one packet
        pkt.datasize = size;
        strcpy(pkt.option1, ucmd.param1); 
        pkt.option2 = (unsigned int) size; 

        //read the file

        reader = read(in_fd, buf, size);
        while (reader < size) { 
            reader += read(f, buf+reader, size-reader);
            if (errno != 0) {
                break;
            }
        }
        if (errno != 0) {
            printf("Read in file %s failed\n", ucmd.param1);
            close(in_fd);
            return 0;
        }
        
        if (send_pkt(channel, pkt) == 0){
            printf("Send failure! \n");
            close(in_fd);
            return 0;
        }

        int err = recv_pkt(channel, &pkt);
        if (err != 1){
            error = pkt.datasize;
            if (err == -2) {
                printf("Bad packet format \n");
                close(in_fd);
                return 0;
            }
            else if (err == -1) {
                printf("Cannot read\n");
                close(in_fd);
                return 0;
            } else {
                printf("Connection closed \n");
                close(in_fd);
                return 0;
            }
        }
        switch (pkt.cmd){
            case -1 : //FORMAT
                printf("Bad format packet \n");
                close(in_fd);
                return 0;
            case -3 : //EXISTS
                printf("The file already exists \n");
                close(in_fd);
                return 0;
            case -4 : //ABORT
                printf("Command fails \n");
                close(in_fd);
                return 0;
            case -5 : //QUOTA
                printf("Command fails \n");
                close(in_fd);
                return 0;
        }

    } else { // we have to send many packets
        while ( (readen = read(in_fd, buf, SIZE)) > 0){
            pkt.datasize = readen;
            strcpy(pkt.option1, ucmd.param1); 
            pkt.option2 = (unsigned int) size;

            if (send_pkt(channel, pkt) == 0){
                printf("Send failure! \n");
                return 0;
            }
        }

        if (readen < 0) {
            printf("Read in file %s failed\n", r_file);
            pkt.cmd = -4;
            pkt.datasize = 0;
            if (send_pkt(channel, pkt) == 0){
                printf("Send failure! \n");
                return 0;
            }
            return 0;
        }
        
    }

    printf("The file has been add correctly ! \n");
    close(in_fd);
    return 1;
}