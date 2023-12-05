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

int cp_client(int channel, usercommand ucmd)
{
    // creation of the packet
    struct edpkt tosend;
    tosend.cmd = 6;
    tosend.datasize = 0;
    memcpy(tosend.option1, ucmd.param1, strlen(ucmd.param1) + 1);
    memcpy(tosend.option2, ucmd.param2, strlen(ucmd.param2) + 1);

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
    if (r.cmd <= 0) // error code or the right code
    {
        return r.cmd;
    }
    else // other cmd code -> RESP error
    {
        return -7;
    }
}