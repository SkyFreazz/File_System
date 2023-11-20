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
        printf("COMMANDS ARE:\n
                \t- help (obvious meaning)\n
                \t- quit or exit (obvious meaning)\n
                \t- restart (reset connection and close open files)\n
                \t- ls (lists server regular files with authorized names)\n
                \t- put filename (copy filename on server)\n
                \t- get filename1 filename2 (copy server's filename1 to client's filename2)\n
                \t- cp filename1 filename2 (copy server's filename1 to server's filename2)\n
                \t- cat filename1 nb (print nb lines of server's filename to screen)\n
                \t- rm filename (remove server's filename)\n

            COMMAND CONSTRAINTS:\n
                \t- A file name must not be longer than 31 characters. It must start with a character between 'a' and 'z' or 'A' and 'Z'. 
                    Then, it can contain only alphanumerical characters, and '_' and '.'\n
                \t- file size must not be greater than 4294967295\n
                \t- cat does not accept more than 1000 lines\n
                \t- overwriting file is forbidden and causes an error\n")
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