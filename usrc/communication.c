/* implementation of communication.h, a library for sending
 * and receiving packets.:
 */
/* for pkt_string*/
#include "../include/utilities.h"
#include "../uinclude/communication.h"

#include <errno.h>
/* for fprintf, stderr,...*/
#include <stdio.h>
/* for read/write,...*/
#include <unistd.h>
/* for memcpy,...*/
#include <string.h>
#include <stdlib.h>


void edpkt_print(struct edpkt pkt) {
    fprintf(stderr, "cmd: %d\n", pkt.cmd);
    fprintf(stderr, "datasize: %hu\n", pkt.datasize);
    fprintf(stderr, "option1: %s\n", pkt.option1);
    fprintf(stderr, "option2: %s\n", pkt.option2);
}




/* a function to read from channel until the amount_to_receive number of byte is read
 * Returns -1 if cannot read
 *         0 if connection closed
 *         1 if successful
 */
int read_until_amount(int channel, char *buf, int amount_to_receive)
{

    int amount_received = 0;
    while (amount_to_receive > 0)
    { // data remains to receive
        amount_received = read(channel, buf, amount_to_receive);
        if (amount_received == -1)
        { // error case
            // print error-associated message on stderr. cf errno.h
            return -8;
        }
        if (amount_received == 0)
        { // connection closed
            // print relevant error message on stderr
            return -8;
        }
        else
        { // amount_received data has been read
            // update amount of data to receive
            amount_to_receive = amount_to_receive - amount_received;
            // points to relevant data location
            buf = buf + amount_received;
        }
    }
    return 1;
}

/* a function to read a packet and parsing it into an edcmd struct
 * Returns -7 RESP
 *         -6 SYNTAX
 *         -8 CLOSED
 *         1 if successful
 */
int recv_pkt(int channel, struct edpkt *cmd)
{

    int err;
    int amount_to_receive;
    char *buf = malloc(4096 * 8); // allocating 4096 bytes to the buffer that will be used to read the packet
    char *bufi = buf;             // index to the next empty position on the buffer buf

    err = read_until_amount(channel, buf, 2); // reading the first 2 byte of data
    if (err != 1)
    { // error case
        return err;
    }
    else
    { // set amount_to_receive
        if (bufi[0] == 'E' && bufi[1] == 'D')
            amount_to_receive = 67; // if the packet starts with "ED", we can read al the header
        else
        {
            return -6;
        };
    }
    bufi += 2; // increase the index by 2 as we already read 2 bytes of data
    // receive the remaining data of the header
    err = read_until_amount(channel, bufi, amount_to_receive);
    bufi += amount_to_receive;
    if (err != 1)
    { // error case
        return err;
    }
    // parsing the data contained in buf in the edcmd struct
    memcpy(&(cmd->cmd), buf + 2, 1);
    memcpy(&(cmd->datasize), buf + 3, 2);
    memcpy(cmd->option1, buf + 5, 32);
    memcpy(cmd->option2, buf + 37, 32);
    // defining the number of bytes that needs to be read for data
    if (cmd->datasize > 4027)
    {
        return -6;
    }
    else
    {
        amount_to_receive = cmd->datasize;
    }
    // reading data
    err = read_until_amount(channel, bufi, amount_to_receive);
    if (err != 1)
    { // error case
        return err;
    }
    // filling data in the struct
    memcpy(cmd->data, buf + 69, amount_to_receive);
    // pkt_string(buf);
    free(buf);

    // handle RESP error code
    if (cmd->cmd <= 0) {
        if (cmd->datasize != 0) {
            edpkt_print(*cmd);
            return -7;
        }
    }
    else if (cmd->cmd == 1) {
        if (cmd->datasize == 0 || strlen(cmd->option1) == 0 || *(unsigned int*)cmd->option2 == 0) {
            edpkt_print(*cmd);
            return -7;
        }
    }
    else if (cmd->cmd == 2) {
        if (cmd->datasize != 0 || strlen(cmd->option1) == 0) {
            edpkt_print(*cmd);
            return -7;
        }
    }
    else if (cmd->cmd == 3) {
        if (strlen(cmd->option1) == 0) {
            edpkt_print(*cmd);
            return -7;
        }
    }
    else if (cmd->cmd == 5) {
        if (strlen(cmd->option1) == 0 || *(unsigned int*)cmd->option1 == 0) {
            edpkt_print(*cmd);
            return -7;
        }
    }
    else if (cmd->cmd == 6) {
        if (cmd->datasize != 0 || strlen(cmd->option1) == 0 || strlen(cmd->option2) == 0) {
            edpkt_print(*cmd);
            return -7;
        }
    }
    
    return 1; // if this line is reached, no error occured.
}

/* a function to send a packet pkt on a socket channel
 * the parameter packet must respect the format.
 * Returns 1 for success and 0 for failure
 */
int send_pkt(int channel, struct edpkt cmd)
{
    int amount_to_send = 69 + cmd.datasize; // length of the packet
    int amount_sent;
    char *buf = malloc(amount_to_send * 8); // create a buffer for the packet
    char *bufi = buf;
    *buf = 'E';
    *(buf + 1) = 'D';
    memcpy(buf + 2, &cmd.cmd, 1);
    memcpy(buf + 3, &cmd.datasize, 2);
    memcpy(buf + 5, cmd.option1, 32);
    memcpy(buf + 37, cmd.option2, 32);
    memcpy(buf + 69, cmd.data, cmd.datasize);
    // send the packet which may require several writes
    while (amount_to_send > 0)
    { // data remains to send
        amount_sent = write(channel, bufi, amount_to_send);
        if (amount_sent == -1)
        { // error case
            // print specific message for closed connection (cf errno.h)
            if (errno == EPIPE)
                fprintf(stderr, "connection closed\n");
            else
                // print error-associated message on stderr cf (errno.h)
                perror("cannot write");
            return 0;
        }
        if (amount_sent == 0)
        { // problem: loop risk
            // print relevant error message on stderr
            fprintf(stderr, "write problem\n");
            return 0;
        }
        else
        { // amount_sent data has been sent
            // update amount of data to send
            amount_to_send = amount_to_send - amount_sent;
            // points to remaining data
            bufi = bufi + amount_sent;
        }
    }
    free(buf);
    return 1; // if this line is reached, no error occured.
}
