
// INCLUDES
/* user defined library for sending and receiving packets */
#include "../uinclude/communication.h"

#include "../uinclude/server/put.h"
#include "../uinclude/server/rm.h"
#include "../uinclude/server/cp.h"
#include "../uinclude/server/cat.h"
#include "../uinclude/server/ls.h"
#include "../uinclude/server/get.h"
#include "../uinclude/server/cipher.h"
#include "../uinclude/server/utils.h"

/* for printf,...*/
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
/* to modify SIGPIPE signal handling, as default behaviour makes
 * the program exit when trying to write to a closed socket.
 * We don't want this.
 */
#include <signal.h>

#include <string.h>
#include <linux/limits.h>
#include <limits.h>

#include <sys/types.h>
#include <sys/stat.h>

#include <dirent.h>

// for chdir
#include <unistd.h>
#include <fcntl.h>

#include <stdint.h>

unsigned long quotasize = ULONG_MAX;
unsigned long quotanumber = ULONG_MAX;
// unsigned char key[33]; // the 256 bits encryption key
// unsigned char iv[17];

unsigned char *key;
unsigned char *iv;

int first_start = 1;
char *path;

// contain the current size of the directory
unsigned long dirsize = 0;
// contain the current number of files in the directory
unsigned long dirnumber = 0;

int isDir(const char *fileName)
{
    struct stat path;

    stat(fileName, &path);

    return !S_ISREG(path.st_mode);
}

int student_server(int channel, int argc, char *argv[])
{
    // Writing to a closed socket causes a SIGPIPE signal, which makes
    // the program exit. The following line inhibits this default behaviour.
    // Then, these problematic writes will simply return -1, put the EPIPE
    // in errno, and not cause an exit.
    // (cf the line with "EPIPE" in send_pkt in usrc/communication.c).
    key = malloc(33 * sizeof(unsigned char));
    iv = malloc(17 * sizeof(unsigned char));
    // in case of restart of the server, we must restore the current directory to the original
    if (first_start)
    {
        path = get_current_abs_path();
        first_start = 0;
    }
    else
    {
        chdir(path);
    }
    signal(SIGPIPE, SIG_IGN);

    // starting args
    for (int i = 0; i < argc; i++)
    {
        if (argv[i][0] == '-')
        {
            if (strcmp(argv[i], "-quotasize") == 0)
            {
                quotasize = atol(argv[i + 1]);
                printf("using a maximum number of %lu bytes\n", quotasize);
            }
            else if (strcmp(argv[i], "-quotanumber") == 0)
            {
                quotanumber = atol(argv[i + 1]);
                printf("using %lu files maximum\n", quotanumber);
            }
            else if (strcmp(argv[i], "-directory") == 0)
            {
                char *dir = argv[i + 1];
                if (!isDir(dir))
                {
                    fprintf(stderr, "%s is not a directory\n", dir);
                    exit(0);
                }
                printf("using %s directory\n", dir);
                chdir(dir);
            }
            else
            {
                fprintf(stderr, "Unknown option %s\n", argv[i]);
                exit(0);
            }
        }
    }
    struct edpkt cmd;
    struct edpkt resp;
    resp.datasize = 0;
    int err;
    // handle login
    // A lot of the functions used to handle the login can be found in utils.c
    err = recv_pkt(channel, &cmd);
    if (err <= 0)
    {
        // if the reception of the packet fails for any reasons, stop the program
        fprintf(stderr, "recv_pkt failed with error %d", err);
        return 0;
    }
    // the first pkt from the server must be the credentials for login
    char *username = cmd.option1;
    User *users; // create a users array
    int user_count = read_users("users", &users);
    switch (cmd.cmd)
    {
    case 8:
        /* code for registering a new user*/
        // check if the user already exist
        printf("register mode\n");
        for (int i = 0; i < user_count; ++i)
        {
            if (strcmp(users[i].username, username) == 0)
            {
                resp.cmd = -10;
                resp.datasize = 0;
                fprintf(stderr, "The user %s\n already exist", username);
                send_pkt(channel, resp);
                free_users(users, user_count);
                return 0;
            }
        }
        // we create a new user
        generate_random_iv(iv);   // we generate a random IV
        generate_random_key(key); // we generate a random KEY
        char cipher_username[48];
        char *separator = ":::";
        char *nl = "\n";
        unsigned int cipher_len = encrypt(username, strlen(username), key, iv, cipher_username); // encrypt function from cypher.c
        char cipher_len_str[11];
        sprintf(cipher_len_str, "%u", cipher_len);
        int f = open("users", O_WRONLY | O_APPEND | O_CREAT, 0666); // we open the users file in order to add a new user to the list
        write_until_amount(username, strlen(username) + 1, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount(cipher_len_str, strlen(cipher_len_str) + 1, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount(cipher_username, cipher_len, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount((char *)iv, 17, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount(nl, strlen(nl), f);
        close(f);
        resp.cmd = 8;
        resp.datasize = 32;
        memcpy(resp.data, key, 32);
        // send the packet to the client containing the key to the new user
        send_pkt(channel, resp);
        printf("user %s created\n", username);
        return 0;
        break;
    case 7:
        /* code for login*/
        if (cmd.datasize != 32)
        {
            fprintf(stderr, "the key received from the client doesn't have the good length");
            resp.cmd = -9; // username or password incorrect
            send_pkt(channel, resp);
            return 0;
        }
        memcpy(key, cmd.data, 32);
        key[32] = '\0';
        int logged = 0;
        for (int i = 0; i < user_count; ++i)
        {
            if (strcmp(users[i].username, username) == 0)
            {
                printf("username found\n");
                char cipher_username[48];
                int crypted_username_len = encrypt(username, strlen(username), key, users[i].iv, cipher_username);
                if (crypted_username_len != users[i].crypted_username_len)
                {
                    // username or password incorrect
                    perror("crypted size have different size\n");
                    break;
                }
                // we compare if the 2 crypted username are equal
                if (compare_bits(users[i].crypted_username, cipher_username, crypted_username_len*sizeof(char)) == 0)
                {
                    printf("user authentificated\n");
                    // the user is connected
                    struct stat st;

                    if (stat(username, &st) == -1)
                    {
                        // Directory does not exist, create it
                        if (mkdir(username, 0755) == -1)
                        {
                            perror("mkdir failed\n");
                            // return a -4 code to client
                            resp.cmd = -4;
                            send_pkt(channel, resp);
                            free_users(users, user_count);
                            return 0;
                        }
                    }
                    // Change directory to "dir"
                    if (chdir(username) == -1)
                    {
                        perror("chdir failed\n");
                        // return a -4 code to client
                        resp.cmd = -4;
                        send_pkt(channel, resp);
                        free_users(users, user_count);
                        return 0;
                    }
                    logged = 1;
                    memcpy(iv, users[i].iv, 16);
                    iv[16] = '\0';

                    resp.cmd = 0;
                    resp.datasize = 0;
                    send_pkt(channel, resp);

                    break; // no need to continue the for loop
                }
                perror("incorrect key\n");
            }
        }
        free_users(users, user_count);
        if (!logged)
        {
            perror("the username or password is incorrect\n");
            resp.cmd = -9; // username or password incorrect
            send_pkt(channel, resp);
            return 0;
        }
        break;

    default:
        perror("the client did not authenticate\n");
        resp.cmd = -9; // username or password incorrect
        send_pkt(channel, resp);
        return 0;
        break;
    }

    // calculate dirsize and dirnumber
    unsigned long filesize;
    dirsize = 0;
    dirnumber = 0;
    int f;
    DIR *d;
    struct dirent *dirs;
    d = opendir(".");
    if (d)
    {
        while ((dirs = readdir(d)) != NULL)
        {
            if (!isDir(dirs->d_name))
            {
                dirnumber += 1;
                f = encode_open(dirs->d_name, O_RDONLY);
                filesize = lseek(f, 0, SEEK_END); // seek to end of file
                dirsize += filesize;
                encode_close(f, dirs->d_name);
            }
        }
        closedir(d);
    }
    printf("dirsize: %lu\n", dirsize);
    printf("dirnumber: %lu\n", dirnumber);

    while (1)
    {
        // get the command from user, exit if it fails
        printf(" -- wait a packet (^C to exit) --\n");
        // get the packet
        err = recv_pkt(channel, &cmd);
        if (err != 1)
        {
            // handle error
            printf("error: %d\n", err);
            if (err == -2)
            {
                struct edpkt response;
                response.datasize = 0;
                response.cmd = -1;
                send_pkt(channel, response);
            }
            break;
        }
        else
        {
            switch (cmd.cmd)
            {
            case 1:
                printf("put command\n");
                err = put_server(channel, cmd);
                break;
            case 2:
                printf("rm command\n");
                err = rm(channel, cmd);
                break;
            case 3:
                printf("get command\n");
                err = get(channel, cmd);
                break;
            case 4:
                printf("ls command\n");
                err = ls(channel, cmd);
                break;
            case 5:
                printf("cat command\n");
                err = cat_server(channel, cmd);
                break;
            case 6:
                printf("cp command\n");
                err = cp_server(channel, cmd);
                break;

            default:
                break;
            }
        }
    }
    return 0;
}
