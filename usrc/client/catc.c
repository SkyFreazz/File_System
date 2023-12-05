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
    int counter = 0; //counter of line 

    //creation of the packet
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
        return -8;
    }

    // reception phase and print the lines
    int err = recv_pkt(channel, &pkt);
    //error handling
    if (err < 0)
    {
        return err;
    }
    if (pkt.cmd != 5)
    {
        if (pkt.cmd < 0) //code error
        {
            return pkt.cmd;
        }
        else //the server send the wrong cmd code -> RESP code
        {
            return -7;
        }
    }

    int size = pkt.datasize;
    int total = *(unsigned int *)pkt.option1;
    char lines[4028];
    memcpy(lines, pkt.data, size);
    lines[size] = '\0';
    for (int i = 0; i < strlen(lines); i++){
        if (lines[i] == '\n'){
            counter++;
        }
        if (counter == numpkt && i >= size){//the server send too much line -> RESP error
            return -7;
        }
        printf("%c", lines[i]);
    }

    //recption of the other packets (if they exist) : 
    for (int i = 1; i < total; i++)
    {
        err = recv_pkt(channel, &pkt);
        //Error handling (same as before)
        if (err < 0)
        {
            return err;
        }
        if (pkt.cmd != 5)
        {
            if (pkt.cmd < 0)
            {
                return pkt.cmd;
            }
            else
            {
                return -7;
            }
        }

        size = pkt.datasize;
        memcpy(lines, pkt.data, size);
        lines[size] = '\0';
        for (int i = 0; i < strlen(lines); i++){
        if (lines[i] == '\n'){
            counter++;
        }
        if (counter == numpkt && i >= size){
            return -7;
        }
        printf("%c", lines[i]);
    }
    }

    return 0;
}