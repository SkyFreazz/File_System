// --------------------------------------------------
//  EXAMPLE.  to replace by your project code        |
// --------------------------------------------------
/* In the example the server receives command line elements
 * from the client in the form of packets 
 *    ----------------------------------------
 *   | nb | command | parameter1 | parameter2 |
 *    ----------------------------------------
 * where 
 * - nb (1 byte) is 0, 1 or 2, the number of parameters,
 * - command (16 bytes) is a (null-terminated) string
 * - parameter1 (32 bytes) is a (null-terminated) string
 * - parameter2 (32 bytes) is a (null-terminated) string
 * irrelevant parameters are omited
 * (w.r.t nb, depending of the command )
 * 
 * Then it writes the command on its terminal (stdout)
 */

// INCLUDES
/* user defined library for sending and receiving packets */
#include "../uinclude/communication.h"
/* for printf,...*/
#include <stdio.h>
/* to modify SIGPIPE signal handling, as default behaviour makes
 * the program exit when trying to write to a closed socket. 
 * We don't want this.
 */
#include <signal.h>

// FUNCTIONS
// ...
// empty because all functions used in example are provided by 
// "provided", "communication" and system provided libraries.
// --------------------------------------------------
//  END of EXAMPLE code to replace                   |
// --------------------------------------------------


// !! This is the function you must implement for your project
// here we provide an implementation related to the example, not
// to the project... return makes the server wait for next client.
void student_server(int channel, int argc, char *argv[]) {
    // Writing to a closed socket causes a SIGPIPE signal, which makes 
    // the program exit. The following line inhibits this default behaviour.
    // Then, these problematic writes will simply return -1, put the EPIPE
    // in errno, and not cause an exit. 
    // (cf the line with "EPIPE" in send_pkt in usrc/communication.c).
    signal(SIGPIPE, SIG_IGN);

    // --------------------------------------------------
    //  EXAMPLE.  to replace by your project code        |
    // --------------------------------------------------

    //buffer to receive packets (max size: 81)
    char recvbuf[81];
    // infinite loop -> use ^C to exit the program
    while (1) {
        // get the command from user, exit if it fails
        printf(" -- wait a packet (^C to exit) --\n");
        // get the packet
        int res = recv_pkt(recvbuf, channel);
        if (!res) return; // return if communication error occured
        //prints the command, relying on the number of parameters
        if (*recvbuf == 0) 
            printf("     command: %s\n", recvbuf+1);
        else if (*recvbuf == 1) 
            printf("     command: %s   param: %s\n", recvbuf+1, recvbuf+17);
        else
            printf("     command: %s   param1: %s   param2: %s\n", recvbuf+1, recvbuf+17, recvbuf+49);
    }
    // --------------------------------------------------
    //  END of EXAMPLE code to replace                   |
    // --------------------------------------------------
}

