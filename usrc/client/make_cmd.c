// INCLUDES
/* to use the provided parse_commandline function. */
#include "../../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>

void make_cmd (char * cmd, int channel){

    usercommand ucmd;
    
    //we check that the 
    if (parse_commandline(&ucmd, cmd) != 1){
        printf("Error in the command %s \n", cmd);
    } 

    //now we search the command
    if (strcmp(ucmd.cmd, "put") == 0){
        printf("command put\n");
        if (put_client(channel, ucmd) == 0){
            printf("Put error \n");
        };
    } else if (strcmp(ucmd.cmd, "rm") == 0){
        printf("command rm\n");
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
}