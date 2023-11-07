#include "../../uinclude/communication.h"
#include <stdio.h>

int rm(int channel, struct edpkt cmd){
    struct edpkt response;
    response.datasize = 0;
    if (remove(cmd.option1)==0){
        printf("The file %s has been successfully deleted",cmd.option1);
        response.cmd=0;
    }
    else{
        printf("Unable to find file");
        response.cmd=-2;
    }
    send_pkt(channel, response);
    return 0;
}