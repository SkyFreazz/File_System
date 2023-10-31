/* to awoid including this header twice */
#ifndef COMMUNICATION_H
#define COMMUNICATION_H


/* a function to send a packet pkt on a socket channel 
 * the parameter packet must respect the format.
 * Returns 1 for success and 0 for failure
 */
int send_pkt(int channel, struct edcmd cmd);

/* a function to read a packet and parsing it into an edcmd struct
* Returns -1 if cannot read
*         -2 if the packet doesn't start with "ED"
*         -3 bad packet format 
*         0 if connection closed
*         1 if successful
*/
int recv_pkt(int channel, struct edcmd *cmd);

#endif