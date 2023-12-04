// INCLUDES
/* to use the provided parse_commandline function. */
#include "../../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>
#include <stdlib.h>

int cat_client(int channel, usercommand ucmd)
{
    struct edpkt pkt;
    pkt.cmd = 5;
    pkt.datasize = 0;
    strcpy(pkt.option1, ucmd.param1);
    unsigned int numpkt = strtoul(ucmd.param2, NULL, 10);
    memcpy(pkt.option2, &numpkt, sizeof(unsigned int));

    // send the packet
    if (send_pkt(channel, pkt) == 0)
    {
        fprintf(stderr, "Send failure! \n");
        return 0;
    }

    // reception phase and print the lines
    int err = recv_pkt(channel, &pkt);
    if (err != 1)
    {
        if (err == -2)
        {
            fprintf(stderr, "Bad packet format \n");
            return 0;
        }
        else if (err == -1)
        {
            fprintf(stderr, "Cannot read\n");
            return 0;
        }
        else
        {
            fprintf(stderr, "Connection closed\n");
            return 0;
        }
    }
    if (pkt.cmd != 5)
    {
        return pkt.cmd;
    }

    int size = pkt.datasize;
    int total = *(unsigned int *)pkt.option1;
    char lines[4028];
    memcpy(lines, pkt.data, size);
    lines[size] = '\0';
    printf("%s", lines);

    for (int i = 1; i < total; i++)
    {
        err = recv_pkt(channel, &pkt);
        if (err != 1)
        {
            if (err == -2)
            {
                fprintf(stderr, "Bad packet format \n");
                return 0;
            }
            else if (err == -1)
            {
                fprintf(stderr, "Cannot read\n");
                return 0;
            }
            else
            {
                fprintf(stderr, "Connection closed\n");
                return 0;
            }
        }
        if (pkt.cmd != 5)
        {
            return pkt.cmd;
        }

        size = pkt.datasize;
        memcpy(lines, pkt.data, size);
       lines[size] = '\0';
        printf("%s", lines);
    }

    return 0;
}