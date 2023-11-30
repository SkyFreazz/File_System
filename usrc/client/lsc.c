// INCLUDES
/* to use the provided parse_commandline function. */
#include "../../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>
#include "../../uinclude/communication.h"

int ls_client(int channel, usercommand ucmd){
    /*
    struct edpkt tosend;
    tosend.cmd = 4;
    send_pkt(channel, tosend);
    
    struct edpkt r;
    int pkt_number = -1;
    char** s;

    for(int i = 0; i < pkt_number | pkt_number == -1; i++){
        recv_pkt(channel, &r);
        
        if (r.cmd < 0){
        // if there is an error
        return r.cmd;

        if (pkt_number == -1){
            // to set the number of packets to get
            pkt_number = r.option1;
        }



    }
    */
   printf("WIP\n");
   return -10;
}

// int sort_dir(char *lsstring);