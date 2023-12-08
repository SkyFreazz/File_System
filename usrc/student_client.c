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

    // to open the files
    #include <fcntl.h>
    #include <unistd.h>
    #include <errno.h>
    #include <stdlib.h>

    // for chdir
    #include <unistd.h>
    #include <fcntl.h>

    // include all the file we create
    #include "../uinclude/client/analyze_cmd.h"

    #include <sys/stat.h>


    // function to change the directory if it is in argument
    int isDir(const char *fileName)
    {
        struct stat path;

        stat(fileName, &path);

        return !S_ISREG(path.st_mode);
    }

    //function to log in
    int login(char* username, char* key, struct edpkt pkt, int channel)
    {
        if (strlen(key) != 32)
        {
            fprintf(stderr, "The key format is not valid\n");
            return 0;
        }
        if (strlen(username) > 31)
        {
            fprintf(stderr, "Too long username\n");
            return 0;
        }
        pkt.cmd = 7;
        memcpy(pkt.option1, username, strlen(username) + 1);
        pkt.datasize = 32;
        memcpy(pkt.data, key, 32);
        if (send_pkt(channel, pkt) == 0)
        {
            fprintf(stderr, "Connection closed \n");
            return 0;
        }
        int err = recv_pkt(channel, &pkt);
        // Error handling
        if (err < 0)
        {
            return 0;
        }
        if (pkt.cmd != 0)
        {
            if (pkt.cmd == -10)
            {
                fprintf(stderr, "Wrong username / password\n");
            }
            return -10;
        }
        return 1;
    }

    int toregister(char* username, struct edpkt pkt, int channel)
    {
        if (strlen(username) > 31)
        {
            fprintf(stderr, "Too long username\n");
            return 0;
        }
        pkt.cmd = 8;
        memcpy(pkt.option1, username, strlen(username) + 1);
        pkt.datasize = 0;
        if (send_pkt(channel, pkt) == 0)
        {
            fprintf(stderr, "Connection closed \n");
            return 0;
        }
        int err = recv_pkt(channel, &pkt);
        // Error handling
        if (err < 0)
        {
            return 0;
        }
        if (pkt.cmd != 8)
        {
            if (pkt.cmd == -10)
            {
                fprintf(stderr, "Username already taken\n");
            }
            return -10;
        }
        char *key = pkt.data;
        key[pkt.datasize] = '\0';
        printf("Your key : %s\n", key);
        return 1;
    }

    int student_client(int channel, int argc, char *argv[])
    {
        // Writing to a closed socket causes a SIGPIPE signal, which makes
        // the program exit. The following line inhibits this default behaviour.
        // Then, these problematic writes will simply return -1 with the EPIPE
        // error in errno and not cause an exit.
        // (cf the line with "EPIPE" in send_pkt in usrc/communication.c).
        signal(SIGPIPE, SIG_IGN);

        // initialize some variable
        int interactive = 0;
        int analyze = 0;
        char *analyze_str;
        char *dir;
        char *username;
        char *key;
        int logged = 0;
        int registered = 0;
        struct edpkt pkt;

        // starting args
        for (int i = 0; i < argc; i++)
        {
            if (argv[i][0] == '-')
            {
                if (strcmp(argv[i], "-interactive") == 0) // interactive in argument
                {
                    interactive = 1;
                }
                else if (strcmp(argv[i], "-analyze") == 0) // analyze in argument
                {
                    analyze = 1;
                    analyze_str = argv[i + 1]; // take the file to analyze
                }
                else if (strcmp(argv[i], "-directory") == 0) // directory in argument
                {
                    dir = argv[i + 1]; // take the directory given in argument
                    if (!isDir(dir))
                    {
                        fprintf(stderr, "%s is not a directory\n", dir);
                        return 0;
                    }
                    chdir(dir);
                }
                else if (strcmp(argv[i], "-login") == 0) // login in argument
                {
                    username = argv[i + 1]; // take the directory given in argument
                    key = argv[i + 2];
                    logged = login(username, key, pkt, channel);
                }
                else if (strcmp(argv[i], "-register") == 0) // register in argument
                {
                    username = argv[i + 1]; // take the directory given in argument
                    registered = toregister(username, pkt, channel);
                }
                else
                {
                    fprintf(stderr, "Unknown option %s\n", argv[i]);
                }
            }
        }

        if (analyze == 1) // analyze mode
        {

            if (logged != 1)
            {
                fprintf(stderr, "You are not logged in");
                return 0;
            }

            // procedure to open the file
            int in_fd;
            int reader;

            if ((in_fd = open(analyze_str, O_RDONLY | O_SYNC, 00644)) < 0)
            {
                fprintf(stderr, "Could not open the file %s\n", analyze_str);
                return 0;
            }

            // take the size of the file
            int size = lseek(in_fd, 0, SEEK_END);
            lseek(in_fd, 0, SEEK_SET);

            char *list_cmd = malloc(size * sizeof(char));

            // read all the file
            reader = read(in_fd, list_cmd, size);
            while (reader < size)
            {
                reader += read(in_fd, list_cmd + reader, size - reader);
                if (errno != 0)
                {
                    break;
                }
            }

            if (errno != 0)
            {
                fprintf(stderr, "Read in file %s failed\n", analyze_str);
                free(list_cmd);
                close(in_fd);
                return 0;
            }

            // execute all the command in the file
            int i = 0;
            int j = 0;
            char *cmd = malloc(size * sizeof(char));
            while (list_cmd[i] != '\0' && j < size)
            {
                while (list_cmd[i] != '\n' && list_cmd[i] != '\0')
                {
                    i++;
                }
                memcpy(cmd, list_cmd + j, i - j);
                cmd[i - j] = '\0';
                int ret = analyze_cmd(cmd, channel);
                if (ret == 0 || ret == 1)
                {
                    free(list_cmd);
                    free(cmd);
                    return ret;
                }
                j = i + 1;
                i++;
            }

            // procedure to close the file
            if (close(in_fd) < 0)
            {
                fprintf(stderr, "Could not close the file %s\n", analyze_str);
            }

            return 0;
            free(list_cmd);
            free(cmd);
        }

        if (interactive == 1) // interactive mode
        {

            int MAXSTR = 100;
            char userStr[MAXSTR];
            username = (char*) malloc(sizeof(char) * 50);
            key = (char*) malloc(sizeof(char) * 50);

            printf("Do you want to register ? (y/n) : ");
            fgets(userStr, MAXSTR, stdin);

            if (strcmp(userStr, "y\n") == 0)
            {
                printf("REGISTER\n");
                while (registered != 1){
                    printf("login : ");
                    fgets(userStr, MAXSTR, stdin);
                    int j = strlen(userStr);
                    memcpy(username, userStr, j-1);
                    username[j-1] = '\0';
                    registered = toregister(username, pkt, channel);
                    if (registered < 0)
                    {
                        return 1;
                    }
                }
                return 1;
            }

            printf("LOGIN\n");
            while(logged != 1)
            { 
                printf("login : ");
                fgets(userStr, MAXSTR, stdin);
                int j = strlen(userStr);
                memcpy(username, userStr, j-1);
                username[j-1] = '\0';
                printf("key : ");
                fgets(userStr, MAXSTR, stdin);
                memcpy(key, userStr, 32);
                key[32] = '\0';
                logged = login(username, key, pkt, channel);
                if (logged < 0)
                {
                    return 1;
                }
            }

            printf("Login successful\n");

            printf("$ ED command > ");                    // For more realism
            while (fgets(userStr, MAXSTR, stdin) != NULL) // we take the command
            {
                int ret = analyze_cmd(userStr, channel);
                if (ret == 0 || ret == 1) // exit or restart command
                {
                    return ret;
                }
                printf("$ ED command > "); // For the next command
            }
        }

        if (analyze == 0 && interactive == 0) // no analyze or interactive mode in argument : same thing as interactive mode without the style
        {

            if (logged != 1)
            {
                fprintf(stderr, "You are not logged in");
                return 0;
            }

            int MAXSTR = 100;
            char userStr[MAXSTR];
            while (fgets(userStr, MAXSTR, stdin) != NULL)
            {
                int ret = analyze_cmd(userStr, channel);
                if (ret == 0 || ret == 1)
                {
                    return ret;
                }
            }
        }
        return 0;
    }

