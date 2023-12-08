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

// include all the file we create
#include "../../uinclude/client/rmc.h"
#include "../../uinclude/client/putc.h"
#include "../../uinclude/client/cpc.h"
#include "../../uinclude/client/getc.h"
#include "../../uinclude/client/lsc.h"
#include "../../uinclude/client/catc.h"

int make_cmd(char *cmd, int channel, int err)
{
    usercommand ucmd;

    // check the command and return a structure with command and parameters in different strings
    if (err != 0)
    {
        printf("%s\n", cmd);
        fprintf(stderr, "Error in analyze_cmd\n");
    }
    else if ((parse_commandline(&ucmd, cmd)) == 0)
    {
        printf("here");
        fprintf(stderr, "Error in the command %s \n", cmd);
        err = -6;
    }
    else
    {
        // display the command
        printf("%s\n", cmd);

        // now we search the command
        if (strcmp(ucmd.cmd, "put") == 0)
        {
            err = put_client(channel, ucmd);
        }
        else if (strcmp(ucmd.cmd, "rm") == 0)
        {
            err = rm_client(channel, ucmd);
        }
        else if (strcmp(ucmd.cmd, "help") == 0)
        {
            printf("COMMANDS ARE:\n\
    - help (obvious meaning)\n\
    - quit or exit (obvious meaning)\n\
    - restart (reset connection and close open files)\n\
    - ls (lists server regular files with authorized names)\n\
    - put pattern (copy all the file that match with pattern on server)\n\
    - get pattern [filename (optional)] (copy server's files that match with pattern to client with the same name if there are several files or with filename if there is one file and filename is write)\n\
    - cp filename1 filename2 (copy server's filename1 to server's filename2)\n\
    - cat filename1 nb (print nb lines of server's filename to screen)\n\
    - rm pattern (remove server's files that match with pattern)\n\
COMMAND CONSTRAINTS:\n\
    - A file name must not be longer than 31 characters. It must start with a character between 'a' and 'z' or 'A' and 'Z'. Then, it can contain only alphanumerical characters, and '_' and '.'\n\
    - file size must not be greater than 4294967295\n\
    - cat does not accept more than 1000 lines\n\
    - overwriting file is forbidden and causes an error\n");
            return 2;
        }
        else if (strcmp(ucmd.cmd, "get") == 0)
        {
            err = get_client(channel, ucmd);
        }
        else if (strcmp(ucmd.cmd, "ls") == 0)
        {
            err = ls_client(channel, ucmd);
        }
        else if (strcmp(ucmd.cmd, "cat") == 0)
        {
            err = cat_client(channel, ucmd);
        }
        else if (strcmp(ucmd.cmd, "cp") == 0)
        {
            err = cp_client(channel, ucmd);
        }
        else if (strcmp(ucmd.cmd, "quit") == 0 || strcmp(ucmd.cmd, "exit") == 0)
        {
            return 0;
        }
        else if (strcmp(ucmd.cmd, "restart") == 0)
        {
            return 1;
        }
        else
        {
            fprintf(stderr, "No command found named : %s \n", ucmd.cmd);
            return 2;
        }
    }

    // Error feedback
    if (err >= 0) // no error
    {
        printf("OK\n");
    }
    else if (err < 0) // there is an error -> we return the error code
    {
        printf("KO %d\n", err);
    }

    // err handling
    switch (err)
    {
    case -1: // FORMAT
        fprintf(stderr, "Bad format packet \n");
        return 2;
        break;
    case -2: // MISS
        fprintf(stderr, "File not found \n");
        return 2;
        break;
    case -3: // EXISTS
        fprintf(stderr, "The file already exists \n");
        return 2;
        break;
    case -4: // ABORT
        fprintf(stderr, "Abort function \n");
        return 2;
        break;
    case -5: // QUOTA
        fprintf(stderr, "Quota excedeed \n");
        return 2;
        break;
    case -6: // SYNTAX
        fprintf(stderr, "Syntax error \n");
        return 2;
        break;
    case -7: // RESP
        fprintf(stderr, "Bad response from server \n");
        return 2;
        break;
    case -8: // CLOSED
        fprintf(stderr, "Connection closed \n");
        return 2;
        break;
    default:
        return 2;
        break;
    }
    return 2;
}