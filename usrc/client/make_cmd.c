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

//include all the file we create
#include "../../uinclude/client/rmc.h"
#include "../../uinclude/client/putc.h"

void make_cmd (char * cmd, int channel){

    usercommand ucmd;
    int err;
    
    //we check that the 
    if (parse_commandline(&ucmd, cmd) != 1){
        printf("Error in the command %s \n", cmd);
    } 

    //now we search the command
    if (strcmp(ucmd.cmd, "put") == 0){
        printf("command put\n");
        err = put_client(channel, ucmd);
    } else if (strcmp(ucmd.cmd, "rm") == 0){
        printf("command rm\n");
        err = rm_client(channel, ucmd);
    } else if (strcmp(ucmd.cmd, "help") == 0){
        printf("command help\n");
    } else if (strcmp(ucmd.cmd, "get") == 0){
        printf("command get\n");
    } else if (strcmp(ucmd.cmd, "ls") == 0){
        printf("command ls\n");
    } else if (strcmp(ucmd.cmd, "cat") == 0){
        printf("command cat\n");
    } else if (strcmp(ucmd.cmd, "cp") == 0){
        printf("command cp\n");
    } else if (strcmp(ucmd.cmd, "quit") == 0 || strcmp(ucmd.cmd, "exit") == 0){
        printf("command exit\n");
        exit(0);
    } else if (strcmp(ucmd.cmd, "restart") == 0){
        printf("command restart\n");
    } else {
        printf("No command found named : %s \n", ucmd.cmd);
    }

    //err handling
    switch (err){
        case -1 : //FORMAT
            printf("Bad format packet \n");
            break;
        case -2 : //MISS
            printf("File not found \n");
            break;
        case -3 : //EXISTS
            printf("The file already exists \n");
            break;
        case -4 : //ABORT
            printf("Command fails \n");
            break;
        case -5 : //QUOTA
            printf("Command fails \n");
            break;
    }
}