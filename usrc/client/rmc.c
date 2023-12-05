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

int rm_client(int channel, usercommand ucmd){
    struct edpkt tosend;
    tosend.cmd = 2;
    tosend.datasize = 0;
    memcpy(tosend.option1, ucmd.param1, strlen(ucmd.param1)+1);
    if (send_pkt(channel, tosend) == 0){
        // connection closed
        return -8;
    }
    struct edpkt r;
    recv_pkt(channel, &r);
    return r.cmd;
}