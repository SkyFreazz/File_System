#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>

#include "../../uinclude/communication.h"
#include "../../uinclude/server/cipher.h"


int ls(int channel, struct edpkt cmd){
    struct edpkt response;
    response.cmd=4;
    response.datasize = 0;
    glob_t globbuf;
    int nb=0; // number of bytes
    int f;
    int filesize=0; // size of the current file
    char* name; // name of the current file
    char* buffer=malloc(11*sizeof(char)); /* We create a buffer to contain the size of our file,
                                             it's 11 bytes long because an int in string is max 2^10 long, plus the /0 char */
    int lensize; // length of the string containing the size of file

    // We want to know the number of bytes to send
    char pattern[32] = "*"; //create our pattern for the glob function
    if (strlen(cmd.option1) > 0) {
        //check if a pattern is provided in the option1 field of the packet
        strcpy(pattern, cmd.option1);
    }
    int err = glob(pattern, 0, NULL, &globbuf);
    if (err != 0) {
        //executed when an unexpected error happen during the execution of the glob command
        //GLOB_NOMATCH happen if the directory is empty
        if (err == GLOB_NOMATCH) {
            *(unsigned int*)response.option1 = 1;
        }
        else {
            fprintf(stderr, "glob error: %d", err);
            response.cmd = -4;
        }     
        send_pkt(channel, response);
        free(buffer);
        return 0;
    }
    
    for (int i=0; i<globbuf.gl_pathc; i++) {
        name=globbuf.gl_pathv[i];
        
        nb+=strlen(name)+1; // +1 for the coma

        // we take the length of our string containing the size of the file
        f = encode_open(name, O_RDONLY);
        if (f == -1) {
            response.cmd = -4;
            send_pkt(channel, response);
            fprintf(stderr,"error: %d", errno);
            free(buffer);
            return 0;
        }
        filesize = lseek(f, 0, SEEK_END);
        sprintf(buffer,"%d",filesize);
        nb+=strlen(buffer)+1; // +1 for the coma
        encode_close(f, name);
        
    }
    if (nb==0){ // If the directory is empty
        response.datasize=0;
        *response.option1=1;
        send_pkt(channel,response);
    }
    nb-=1; //We don't count the last comma implemented
    unsigned int np=nb/4027; // np is the number of packet
    if (nb%4027 !=0)
        np+=1;
    memcpy(response.option1,&np,sizeof(unsigned int));
    char *buf=response.data;
    int n_wrt=nb;
    response.datasize=4027;
    int k=0; // it's the cursor of our data response
    int diff=0; // if the data is too long for the packet, we determine the rest bytes we can send with this packet
    
    // Now we send our data
    for (int i=0; i<globbuf.gl_pathc; i++) {
        name=globbuf.gl_pathv[i];        
            // if the name of file is too long for the remaining bytes of packet
            if ((k+strlen(name))>4027){
                diff=4026-k; // number of bytes left
                memcpy(buf+k,name,diff);
                send_pkt(channel, response);
                k=strlen(name)-diff;
                memcpy(buf,name+diff-1,k);
                buf[k]=',';
                k+=1;
                n_wrt-=(strlen(name)+1);
            }

            // if we can't implement the coma 
            else if((k+strlen(name))==4027){
                send_pkt(channel,response);
                buf[0]=',';
                k=1;
                n_wrt-=1;
            }
            
            // We have the place so we just implement our data
            else{
                memcpy(buf+k,name,strlen(name));
                k+=strlen(name);
                buf[k]=',';
                k+=1;
                n_wrt-=(strlen(name)+1);
                if (k==4027){
                    send_pkt(channel,response);
                    k=0;
                }
            }

            // We take the size of the file now
            f = encode_open(name, O_RDONLY);
            if (f == -1) {
                response.cmd = -4;
                send_pkt(channel, response);
                fprintf(stderr,"error: %d", errno);
                return 0;
            }
            filesize = lseek(f, 0, SEEK_END);
            sprintf(buffer,"%d",filesize);
            lensize=strlen(buffer);
            encode_close(f, name);

            // if the string representing the size of file is too long for the remaining bytes of data
            if ((k+lensize)>4027){
                diff=4026-k; // number of bytes left
                memcpy(buf+k,buffer,diff);
                send_pkt(channel, response);
                k=lensize-diff;
                memcpy(buf,buffer+diff-1,k);
                n_wrt-=lensize;
                if (n_wrt!=0){ // Verify if we have to implement a coma
                    buf[k]=',';
                    k+=1;
                    n_wrt-=1;
                }
            }

            // if we can't implement the coma and it's not the last size to implement
            else if ((k+lensize)==4027 && nb!=0){
                send_pkt(channel,response);
                np-=1;
                buf[0]=',';
                k=1;
                n_wrt-=1;
            }

            // We have the place so we just implement our data
            else{
                memcpy(buf+k,buffer,lensize);
                k+=lensize;
                if (n_wrt!=0){ // Verify if we have to implement the coma
                    buf[k]=',';
                    k+=1;
                    n_wrt-=1;
                }
                if (k==4027){
                    send_pkt(channel,response);
                    k=0;
                }
                n_wrt-=lensize;
            }
        
    }
    // Verify we have to send a last packet or not
    if (nb%4027!=0){
        response.datasize=nb%4027;
        send_pkt(channel,response);
    }
    globfree(&globbuf);
    free(buffer);
    return 0;
}