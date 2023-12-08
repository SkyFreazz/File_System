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

extern int interactive;

int ls_client(int channel, usercommand ucmd)
{
    // Creation of the packet
    struct edpkt tosend;
    tosend.cmd = 4;
    tosend.datasize = 0;
    // Sending the packet
    if (send_pkt(channel, tosend) == 0)
    {
        fprintf(stderr, "Send failure! \n");
        return -8;
    }

    // Reception of the packet & printing the content
    struct edpkt r;
    unsigned int pkt_number = -1;
    int MAXDATASIZE = 4027;
    char *s;
    int c = 0; // next position available
    int err;

    for (int i = 0; ((i < pkt_number) | (pkt_number == -1)); i++)
    {
        err = recv_pkt(channel, &r);
        // Error handling
        if (err < 0)
        {
            return err;
        }
        if (r.cmd != 4)
        {
            if (r.cmd < 0) // Error code
            {
                return r.cmd;
            }
            else // Naither error code nor right code -> RESP code
            {
                return -7;
            }
        }

        if (pkt_number == -1)
        {
            // to set the number of packets to get
            memcpy(&pkt_number, r.option1, sizeof(unsigned int));
            s = (char *)malloc(sizeof(char) * MAXDATASIZE * pkt_number);
        }

        memcpy(s + c, r.data, r.datasize);
        c += r.datasize;
    }

    if (interactive == 1)
    {
        printf("   ");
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
                if (interactive == 1)
                {
                    printf("   ");
                }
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
        if (comma != 1) // The server doesn't send the file and the size correctly -> RESP code
        {
            return -7;
        }
    }
    free(s);
    return r.cmd;
}
