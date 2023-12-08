// INCLUDES
/* to use the provided parse_commandline function. */
#include "../../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "../../uinclude/communication.h"

// Creation of a function that will write all the buffer we give
int write_until_amount(char *buf, int amount_to_write, int f) {
    int amount_written = 0;
    int written;
    while (amount_written < amount_to_write) {
        written = write(f, buf+amount_written, amount_to_write-amount_written);
        if (written <= 0) {
            fprintf(stderr, "error %d during write", errno);
            return written;
        }
        amount_written += written;
    }
    return 1;
}

int get_client(int channel, usercommand ucmd)
{
    // Creation of the packet
    struct edpkt tosend;
    int err;
    tosend.cmd = 3;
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
    err = recv_pkt(channel, &r);
    // Error handling
    if (err < 0)
    {
        return err;
    }
    if (r.cmd != 3)
    {
        if (r.cmd < 0) // Error code
        {
            return r.cmd;
        }
        else // neither the right code and nor an error code -> RESP error
        {
            return -7;
        }
    }
    if (strcmp(ucmd.param1, r.option1) != 0) // We check that the filename the server sends us is the same as at the start
    {
        return -7;
    }

    // Open the file we will write in
    int filesize = *(unsigned int *)r.option2;
    char *filename = ucmd.param2;
    int f;

    if ((f = open(filename, O_RDONLY)) != -1)
    {
        // file already exist
        close(f);
        return -3;
    }

    f = open(filename, O_WRONLY | O_CREAT, 0777);
    if (filesize <= 4027)
    {
        // handle one packet file
        write_until_amount(r.data, filesize, f);
    }
    else
    {
        // handle multipackets file
        write_until_amount(r.data, r.datasize, f);
        int amount_written = r.datasize;
        while (amount_written < filesize)
        {
            err = recv_pkt(channel, &r);
            // error handling (same as before)
            if (err < 0)
            {
                close(f);
                remove(filename);
                return err;
            }
            if (r.cmd != 3)
            {
                if (r.cmd < 0)
                {
                    close(f);
                    remove(filename);
                    return r.cmd;
                }
                else
                {
                    close(f);
                    remove(filename);
                    return -7;
                }
            }
            if (strcmp(ucmd.param1, r.option1) != 0)
            {
                close(f);
                remove(filename);
                return -7;
            }
            write_until_amount(r.data, r.datasize, f);
            amount_written += r.datasize;
            // handle errors
        }
    }
    close(f);
    return r.cmd;
}