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

int rm_client(int channel, usercommand ucmd)
{
    // Creation of the packet
    struct edpkt tosend;
    tosend.cmd = 2;
    tosend.datasize = 0;
    memcpy(tosend.option1, ucmd.param1, strlen(ucmd.param1) + 1);

    // Sending the packet 
    if (send_pkt(channel, tosend) == 0)
    {
        fprintf(stderr, "Send failure! \n");
        return -8;
    }

    // Reception of the packet
    struct edpkt r;
    int err = recv_pkt(channel, &r);
    // Error handling
    if (err < 0)
    {
        return err;
    }
    if (r.cmd <= 0) // Error codde or right code
    {
        return r.cmd;
    }
    else // RESP code
    {
        return -7;
    }
}