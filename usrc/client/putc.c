// INCLUDES
/* to use the provided parse_commandline function. */
#include "../../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>

// to open the files
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>

int put_client(int channel, usercommand ucmd)
{
    const int SIZE = 4027;
    struct edpkt pkt;
    pkt.cmd = 1;

    // procedure to open the file
    int in_fd;
    int reader;

    if ((in_fd = open(ucmd.param1, O_RDONLY | O_SYNC, 00644)) < 0)
    {
        printf("Could not open the file %s\n", ucmd.param1);
        return 0;
    }

    // Search the size of the file
    unsigned int size = lseek(in_fd, 0, SEEK_END);
    lseek(in_fd, 0, SEEK_SET);
    printf("size : %d\n", size);

    // add datasize in the packet
    memcpy(pkt.option2, &size, sizeof(unsigned int));

    char *buf = malloc(SIZE * sizeof(char));

    if (size <= SIZE)
    { // we can just send one packet
        pkt.datasize = size;
        strcpy(pkt.option1, ucmd.param1);

        // read the file
        reader = read(in_fd, buf, size);
        while (reader < size)
        {
            reader += read(in_fd, buf + reader, size - reader);
            if (errno != 0)
            {
                break;
            }
        }
        if (errno != 0)
        {
            printf("Read in file %s failed\n", ucmd.param1);
            close(in_fd);
            free(buf);
            return 0;
        }

        // add the data in the packet
        memcpy(pkt.data, buf, reader);

        // send the packet
        if (send_pkt(channel, pkt) == 0)
        {
            printf("Send failure! \n");
            close(in_fd);
            free(buf);
            return 0;
        }
        // procedure if we have an error
        int err = recv_pkt(channel, &pkt);
        if (err != 1)
        {
            if (err == -2)
            {
                printf("Bad packet format \n");
                close(in_fd);
                free(buf);
                return 0;
            }
            else if (err == -1)
            {
                printf("Cannot read\n");
                close(in_fd);
                free(buf);
                return 0;
            }
            else
            {
                printf("Connection closed \n");
                close(in_fd);
                free(buf);
                return 0;
            }
        }
        if (pkt.cmd != 0)
        {
            return pkt.cmd;
        }
    }
    else
    { // we have to send many packets
        unsigned int remain = size;
        while ((reader = read(in_fd, buf, SIZE)) > 0)
        { // read the file with a max size of 4027
            // add the size of the data, the name of the file and the data in the packet
            while (reader < SIZE && reader < remain)
            {
                reader += read(in_fd, buf + reader, SIZE - reader);
                if (errno != 0)
                {
                    break;
                }
            }
            if (errno != 0)
            {
                printf("Read in file %s failed\n", ucmd.param1);
                pkt.cmd = -4;
                pkt.datasize = 0;
                // send the ABORT
                if (send_pkt(channel, pkt) == 0)
                {
                    printf("Send failure! \n");
                }
                close(in_fd);
                free(buf);
                return 0;
            }

            remain -= reader;
            pkt.datasize = reader;
            strcpy(pkt.option1, ucmd.param1);
            memcpy(pkt.data, buf, reader);

            // send the packet
            if (send_pkt(channel, pkt) == 0)
            {
                printf("Send failure! \n");
                close(in_fd);
                free(buf);
                return 0;
            }

            // received the answer of the server
            int err = recv_pkt(channel, &pkt);
            if (err != 1)
            {
                if (err == -2)
                {
                    printf("Bad packet format \n");
                    close(in_fd);
                    free(buf);
                    return 0;
                }
                else if (err == -1)
                {
                    printf("Cannot read\n");
                    close(in_fd);
                    free(buf);
                    return 0;
                }
                else
                {
                    printf("Connection closed \n");
                    close(in_fd);
                    free(buf);
                    return 0;
                }
            }
            if (pkt.cmd != 0)
            {
                return pkt.cmd;
            }
        }

        // problem to read the file -> ABORT
        if (reader < 0)
        {
            printf("Read in file %s failed\n", ucmd.param1);
            pkt.cmd = -4;
            pkt.datasize = 0;
            // send the ABORT
            if (send_pkt(channel, pkt) == 0)
            {
                printf("Send failure! \n");
                close(in_fd);
                free(buf);
                return 0;
            }
        }
    }
    close(in_fd);
    free(buf);
    return pkt.cmd;
}
