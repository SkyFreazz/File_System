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
#include "../../uinclude/communication.h"

int ls_client(int channel, usercommand ucmd)
{

    struct edpkt tosend;
    tosend.cmd = 4;
    if (send_pkt(channel, tosend) == 0){
        // connection closed
        return -8;
    }

    struct edpkt r;
    unsigned int pkt_number = -1;
    int MAXDATASIZE = 4027;
    char *s;
    int c = 0; // next position available

    for (int i = 0; ((i < pkt_number) | (pkt_number == -1)); i++)
    {
        recv_pkt(channel, &r);

        if (r.cmd < 0)
        {
            // if there is an error
            return r.cmd;
        }

        if (pkt_number == -1)
        {
            // to set the number of packets to get
            memcpy(&pkt_number, r.option1, sizeof(unsigned int));
            s = (char *)malloc(sizeof(char) * MAXDATASIZE * pkt_number);
        }

        memcpy(s + c, r.data, r.datasize);
        c += r.datasize + 1;
    }

    s[c] = '\0'; // end of string
    c += 1;

    if (!sort_dir(s))
    {
        // wrong format for s
        return -4;
    }

    int comma = 0;
    for (int i = 0; i < c; i++)
    {
        if (s[i] == ',')
        {
            if (comma == 0)
            {
                // between file name and size
                printf("\t\t");
                comma++;
            }
            else
            {
                // end of line
                printf("\n");
                comma--;
            }
        }
        else
        {
            if (s[i] != '\0')
            {
                printf("%c", s[i]);
            }
        }
    }

    if (c > 2)
    {
        printf("\n");
    }
    free(s);
    return 0;
}
