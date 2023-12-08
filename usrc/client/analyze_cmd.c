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
// For the pattern matching
#include <glob.h>

// include all the file we create
#include "../../uinclude/client/make_cmd.h"
#include "../../uinclude/client/analyze_cmd.h"

//function to retrieve files respecting the pattern (filename) on the server side
int lsstar(char *filename, int channel, struct tab_files *tab)
{
    //Creation of the packet
    struct edpkt pkt;
    pkt.cmd = 4;
    pkt.datasize = 0;
    strcpy(pkt.option1, filename);

    // Sending the packet
    if (send_pkt(channel, pkt) == 0)
    {
        fprintf(stderr, "Send failure! \n");
        return -8; // modify if necessary
    }

    //Reception of the packet
    struct edpkt r;
    unsigned int pkt_number = -1;
    int MAXDATASIZE = 4027;
    char *recup;
    int c = 0; // next position available

    for (int i = 0; ((i < pkt_number) | (pkt_number == -1)); i++)
    {
        int err = recv_pkt(channel, &r);
        if (r.datasize == 0)
        {
            return -2;
        }
        // Error handling
        if (err < 0)
        {
            return err;
        }
        if (r.cmd != 4)
        {
            if (r.cmd < 0) // Error code
            {
                return r.cmd;
            }
            else // Naither error code nor right code -> RESP code
            {
                return -7;
            }
        }
        if (pkt_number == -1)
        {
            // to set the number of packets to get
            memcpy(&pkt_number, r.option1, sizeof(unsigned int));
            recup = (char *)malloc(sizeof(char) * MAXDATASIZE * pkt_number);
        }

        memcpy(recup + c, r.data, r.datasize);
        c += r.datasize + 1;
    }

    recup[c] = '\0'; // end of string
    c += 1;

    //Counter to know the number of file
    int size = 0;
    char *file;
    char *recup_size = malloc(c * sizeof(char));
    strcpy(recup_size, recup);
    if ((file = strtok(recup_size, ",")) != NULL)
    {
        size++;
    }
    while ((file = strtok(NULL, ",")) != NULL)
    {
        size++;
    }
    free(recup_size);

    if (size % 2 != 0) //somethng is missing in the packet -> RESP error
    {
        return -7;
    }

    //Take all the filename
    size = size / 2;
    char **files = malloc(size * sizeof(char *));

    char *recup_cmd = malloc(c * sizeof(char));
    strcpy(recup_cmd, recup);
    file = strtok(recup_cmd, ",");
    files[0] = malloc(strlen(file) * sizeof(char));
    strcpy(files[0], file);
    file = strtok(NULL, ",");
    for (int i = 1; i < size; i++)
    {
        file = strtok(NULL, ",");
        files[i] = malloc(strlen(file) * sizeof(char));
        strcpy(files[i], file);
        file = strtok(NULL, ",");
    }
    free(recup_cmd);
    tab->argc = size;
    tab->argv = files;
    return 0;
}

//function to free the char** in the struct
void free_tab(struct tab_files *tab)
{
    for (int i = 0; i < tab->argc; i++)
    {
        free(tab->argv[i]);
    }
    free(tab->argv);
}

//function that will check if we need to put, remove or get serveral files
int analyze_cmd(char *line_cmd, int channel)
{
    glob_t globbuf;
    int ret;
    int err = 0;
    char *cmd;

    // Searching for the command
    char *buf = malloc(strlen(line_cmd) * sizeof(char));
    strcpy(buf, line_cmd);
    if ((cmd = strtok(buf, " \n\r")) == NULL)
    {
        printf("\n");
        return 2;
    }

    if (strcmp(cmd, "put") == 0)
    {
        //Retrieve the parameter
        char *param = strtok(NULL, " \n\r");
        if (param == NULL) // No parameter -> SYNTAX error
        {
            fprintf(stderr, "Error command");
            ret = make_cmd(line_cmd, channel, -6);
            free(buf);
            return ret;
        }
        //take all the file w. glob
        glob(param, 0, NULL, &globbuf);
        if (globbuf.gl_pathc == 0) //no file corresponding to the pattern -> MISS error
        {
            ret = make_cmd(line_cmd, channel, -2);
            free(buf);
            return ret;
        }
        for (int k = 0; k < globbuf.gl_pathc; k++) //we do the put function for all the file
        {
            char *send_cmd = malloc(70 * sizeof(char));
            strcpy(send_cmd, cmd);
            strcat(send_cmd, " ");
            strcat(send_cmd, globbuf.gl_pathv[k]);
            ret = make_cmd(send_cmd, channel, err);
            free(send_cmd);
        }
        globfree(&globbuf);
    }
    else if (strcmp(cmd, "rm") == 0)
    {
        //Retrieve the parameter
        char *param = strtok(NULL, " \n\r");
        if (param == NULL) // check if we have a parameter to avoid error
        {
            fprintf(stderr, "Error command");
            ret = make_cmd(line_cmd, channel, -6);
            free(buf);
            return ret;
        }
        struct tab_files tab;
        tab.argc = 0;
        err = lsstar(param, channel, &tab); //take all the file that match with the param
        if (err != 0) //error in the lsstar
        {
            ret = make_cmd(line_cmd, channel, err);
            free(buf);
            return ret;
        }
        if (tab.argc == 0) //no file corresponding to the pattern -> MISS error
        {
            ret = make_cmd(line_cmd, channel, -2);
            free(buf);
            return ret;
        }
        for (int k = 0; k < tab.argc; k++) //we do the rm function for all the file
        {
            char *send_cmd = malloc(70 * sizeof(char));
            strcpy(send_cmd, cmd);
            strcat(send_cmd, " ");
            strcat(send_cmd, tab.argv[k]);
            ret = make_cmd(send_cmd, channel, err);
            free(send_cmd);
        }
        free_tab(&tab);
    }
    else if (strcmp(cmd, "get") == 0)
    {
        //retrieve the first parameter
        char *param = strtok(NULL, " \n\r");
        if (param == NULL) // check if we have a parameter to avoid error
        {
            fprintf(stderr, "Error command");
            ret = make_cmd(line_cmd, channel, -6);
            free(buf);
            return ret;
        }
        //retrieve the second parameter (if it exists)
        char *param2 = strtok(NULL, " \n\r");
        struct tab_files tab;
        tab.argc = 0;
        int err = lsstar(param, channel, &tab); //check if all the file match with the param
        if (err != 0) //error in lsstar
        {
            ret = make_cmd(line_cmd, channel, err);
            free(buf);
            return ret;
        }
        if (tab.argc == 0) //no file coreesponding to the pattern -> MISS error
        {
            ret = make_cmd(line_cmd, channel, -2);
            free(buf);
            return ret;
        }
        if (tab.argc == 1) //we do the get function for the only file that match with the pattern
        {
            if (param2 == NULL) //no second parameter -> we use the same name as the server's file name
            {
                char *send_cmd = malloc(70 * sizeof(char));
                strcpy(send_cmd, cmd);
                strcat(send_cmd, " ");
                strcat(send_cmd, tab.argv[0]);
                strcat(send_cmd, " ");
                strcat(send_cmd, tab.argv[0]);
                ret = make_cmd(send_cmd, channel, err);
                free(send_cmd);
                free_tab(&tab);
                free(buf);
                return ret;
            }
            else // we use the second parameter to copy the file in the client
            {
                char *send_cmd = malloc(70 * sizeof(char));
                strcpy(send_cmd, cmd);
                strcat(send_cmd, " ");
                strcat(send_cmd, tab.argv[0]);
                strcat(send_cmd, " ");
                strcat(send_cmd, param2);
                ret = make_cmd(send_cmd, channel, err);
                free(send_cmd);
                free_tab(&tab);
                free(buf);
                return ret;
            }
        }
        for (int k = 0; k < tab.argc; k++) //we do the get function for all the file
        {
            char *send_cmd = malloc(70 * sizeof(char));
            strcpy(send_cmd, cmd);
            strcat(send_cmd, " ");
            strcat(send_cmd, tab.argv[k]);
            strcat(send_cmd, " ");
            strcat(send_cmd, tab.argv[k]);
            ret = make_cmd(send_cmd, channel, err);
            free(send_cmd);
        }
        free_tab(&tab);
    }
    else //we can just do the make_cmd function
    {
        ret = make_cmd(line_cmd, channel, err);
    }
    free(buf);
    return ret;
}