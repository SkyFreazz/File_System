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
    //Initialization of variables
    const int SIZE = 4027;
    int err;
    struct edpkt pkt;
    struct edpkt resp_pkt;

    //Creation of the packet
    pkt.cmd = 1;
    strcpy(pkt.option1, ucmd.param1);

    // procedure to open the file
    int in_fd;
    int reader;

    if ((in_fd = open(ucmd.param1, O_RDONLY)) < 0)
    {
        fprintf(stderr, "Could not open the file %s\n", ucmd.param1);
        return -2;
    }

    // Search the size of the file
    unsigned int size = lseek(in_fd, 0, SEEK_END);
    lseek(in_fd, 0, SEEK_SET);

    // add datasize in the packet
    memcpy(pkt.option2, &size, sizeof(unsigned int));

    char *buf = malloc(SIZE * sizeof(char));
    errno = 0;
    if (size <= SIZE)
    { // we can just send one packet
        pkt.datasize = size;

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
            fprintf(stderr, "Read in file %s failed\n", ucmd.param1);
            close(in_fd);
            free(buf);
            return -8;
        }

        // add the data in the packet
        memcpy(pkt.data, buf, reader);

        // send the packet
        if (send_pkt(channel, pkt) == 0)
        {
            fprintf(stderr, "Send failure! \n");
            close(in_fd);
            free(buf);
            return -8;
        }
        // Error handling
        err = recv_pkt(channel, &resp_pkt);
        if (err < 0)
        {
            close(in_fd);
            free(buf);
            return err;
        }

        if (resp_pkt.cmd <= 0) //Error code or right code
        {
            close(in_fd);
            free(buf);
            return resp_pkt.cmd;
        }
        else //RESP code
        {
            close(in_fd);
            free(buf);
            return -7;
        }
    }
    else
    { // we have to send many packets
        unsigned int remain = size;

        // procedure to send the first packet
        reader = read(in_fd, buf, SIZE);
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
            fprintf(stderr, "Read in file %s failed\n", ucmd.param1);
            close(in_fd);
            free(buf);
            return -8;
        }

        remain -= reader;
        pkt.datasize = reader;
        memcpy(pkt.data, buf, reader);

        // send the first packet
        if (send_pkt(channel, pkt) == 0)
        {
            fprintf(stderr, "Send failure! \n");
            close(in_fd);
            free(buf);
            return -8;
        }

        // received the answer of the first server
        err = recv_pkt(channel, &resp_pkt);
        //Error handling (same as before)
        if (err < 0)
        {
            close(in_fd);
            free(buf);
            return err;
        }
        if (resp_pkt.cmd < 0)
        {
            close(in_fd);
            free(buf);
            return resp_pkt.cmd;
        }
        if (resp_pkt.cmd > 0)
        {
            close(in_fd);
            free(buf);
            return -7;
        }

        // No problem -> we send the other packets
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
                fprintf(stderr, "Read in file %s failed\n", ucmd.param1);
                pkt.cmd = -4;
                pkt.datasize = 0;
                // send the ABORT
                if (send_pkt(channel, pkt) == 0)
                {
                    fprintf(stderr, "Send failure! \n");
                    close(in_fd);
                    free(buf);
                    return -8;
                }
                close(in_fd);
                free(buf);
                return -8;
            }

            remain -= reader;
            pkt.datasize = reader;
            memcpy(pkt.data, buf, reader);

            // send the packet
            if (send_pkt(channel, pkt) == 0)
            {
                fprintf(stderr, "Send failure! \n");
                close(in_fd);
                free(buf);
                return -8;
            }
        }

        // problem to read the file -> ABORT
        if (reader < 0)
        {
            fprintf(stderr, "Read in file %s failed\n", ucmd.param1);
            pkt.cmd = -4;
            pkt.datasize = 0;
            // send the ABORT
            if (send_pkt(channel, pkt) == 0)
            {
                fprintf(stderr, "Send failure! \n");
                close(in_fd);
                free(buf);
                return -8;
            }
        }

        // received the answer of the first server
        err = recv_pkt(channel, &resp_pkt);
        //Error handling (same as before)
        if (err < 0)
        {
            close(in_fd);
            free(buf);
            return err;
        }
        if (resp_pkt.cmd <= 0)
        {
            close(in_fd);
            free(buf);
            return resp_pkt.cmd;
        }
        else
        {
            close(in_fd);
            free(buf);
            return -7;
        }
    }
    close(in_fd);
    free(buf);
    return resp_pkt.cmd;
}
