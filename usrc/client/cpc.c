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

int cp_client(int channel, usercommand ucmd){
    struct edpkt tosend;
    tosend.cmd = 6;
    printf("%s\n", ucmd.param1);
    printf("%s\n", ucmd.param2);
    memcpy(tosend.option1, ucmd.param1, strlen(ucmd.param1));
    memcpy(tosend.option2, ucmd.param2, strlen(ucmd.param2));
    return send_pkt(channel, tosend);
}