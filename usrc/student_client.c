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

    int interactive  = 0;
    int analyze = 0;

    //starting args
    for (int i=0;i<argc;i++) {
        if (argv[i][0] == '-') {
            if (strcmp(argv[i], "-interactive") == 0) {
                interactive = 1;
                printf("Interactive mode");
            }
            else if (strcmp(argv[i], "-analyze") == 0) {
                int analyze = 1;
                char* analyze_str = argv[i + 1];
                printf("Analyze mode");
            }
            else if (strcmp(argv[i], "-directory") == 0) {
                char *dir = argv[i+1];
                printf("using %s directory\n", dir);
            }
            else {
                fprintf(stderr,"Unknown option %s\n", argv[i]);
            }
        }
    }

    if(analyze == 1){
        
    }
    if(interactive == 1){

    }
}
