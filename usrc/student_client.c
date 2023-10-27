// --------------------------------------------------
//  EXAMPLE.  to replace by your project code        |
// --------------------------------------------------
/* In the example the client analyzes command lines provided by the user 
 * by way of the provided parse_commandline function. Then it sends 
 * the command line elements to the server which prints them to its terminal.
 * The example packet format (different from the one of the subject) is
 *    ----------------------------------------
 *   | nb | command | parameter1 | parameter2 |
 *    ----------------------------------------
 * where 
 * - nb (1 byte) is 0, 1 or 2, the number of parameters,
 * - command (16 bytes) is a (null-terminated) string
 * - parameter1 (32 bytes) is a (null-terminated) string
 * - parameter2 (32 bytes) is a (null-terminated) string
 * irrelevant parameters are not sent
 * (w.r.t nb, depending of the command )
 */

// INCLUDES
/* to use the provided parse_commandline function. */
#include "../include/utilities.h"
/* user defined library for sending and receiving packets */
#include "../uinclude/communication.h"
/* for stdin,...*/
#include <stdio.h>
/* for memcpy,...*/
#include <string.h>
/* to modify SIGPIPE signal handling, as default behaviour makes
 * the program exit when trying to write to a closed socket. 
 * We don't want this.
 */
#include <signal.h>

// FUNCTIONS
// ...
// empty because all used functions in this example are provided by
// "provided", "communication" and system provided libraries.
// --------------------------------------------------
//  END of EXAMPLE code to replace                   |
// --------------------------------------------------


// !! This is the function you must implement for your project
// here we provide an implementation related to the example, not
// to the project... return 0 to exit or another value to restart 
// the client.

int student_client(int channel, int argc, char *argv[]) {
    // Writing to a closed socket causes a SIGPIPE signal, which makes 
    // the program exit. The following line inhibits this default behaviour.
    // Then, these problematic writes will simply return -1 with the EPIPE
    // error in errno and not cause an exit. 
    // (cf the line with "EPIPE" in send_pkt in usrc/communication.c).
    signal(SIGPIPE, SIG_IGN);

    // --------------------------------------------------
    //  EXAMPLE.  to replace by your project code        |
    // --------------------------------------------------

    // illustrate sort_dir
    char arr[] = "fileC,100,fileA,50,fileB,75";
    printf("\nIllustrating function sort_dir\n string before: %s\n",arr);
    if(!sort_dir(arr))
        fprintf(stderr," Error while sorting\n\n");
    else
        printf(" string after: %s\n\n", arr);

    // illustrate client...
    printf("Illustrating client\nS");
    //buffer to receive the command line
    char cmdline[128];
    //buffer to build the packet to send (max size: 81)
    char sendbuf[81];
    // structure to fill with parse_commandline
    usercommand parsed_cmd;
    // print info to terminal
    printf("(^C to exit)\n\n");
    // infinite loop -> use ^C to exit the program 
    while (1) {
        // get the command from user, exit if it fails
        printf("type a command > ");
        if(! fgets(cmdline, 128, stdin)){
            printf("cannot read command line\n");
            // return 0 to exit
            return 0;
        }
        // parse it
        int test = parse_commandline(&parsed_cmd, cmdline);
        if (test) { // parsing successful
            // prepare packet to send
            // 1. fill all fields except the number of parameters. 
            //    To simplify the example, unused parameters are 
            //    also copied, but they won't be send
            memcpy(sendbuf+1, parsed_cmd.cmd, 16); // copy command
            memcpy(sendbuf+17, parsed_cmd.param1, 32); // 1st parameter
            memcpy(sendbuf+49, parsed_cmd.param2, 32); // snd parameter
            // 2. set the number or parameter (command dependent)
            if (   strcmp(parsed_cmd.cmd,"help") == 0
                || strcmp(parsed_cmd.cmd,"quit") == 0
                || strcmp(parsed_cmd.cmd,"restart") == 0
                || strcmp(parsed_cmd.cmd,"ls") == 0 )
                *sendbuf = 0; //command without parameter
            else if ( strcmp(parsed_cmd.cmd,"put") == 0
                || strcmp(parsed_cmd.cmd,"rm") == 0 )
                *sendbuf = 1; //command with 1 parameter
            else 
                *sendbuf = 2; //command with 1 parameter
            // 3. try to send the packet
            int res = send_pkt(sendbuf, channel);
            // return 1 to restart if somme communication error occured
            if (!res) return 1; 
        }
    }
    // --------------------------------------------------
    //  END of EXAMPLE code to replace                   |
    // --------------------------------------------------
}
