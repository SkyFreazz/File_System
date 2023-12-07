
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
#include <time.h>

typedef struct
{
    char *username; // Plain text username
    unsigned int crypted_username_len;
    char *crypted_username; // Encrypted username with the client's key
    unsigned char *iv;      // Initialization Vector used during the encryption
} User;

int read_users(const char *filename, User **users_out);
int compare_bits(void *ptr1, void *ptr2, size_t n);
char *get_current_abs_path();
void generate_random_iv(unsigned char iv[17]);
void generate_random_key(unsigned char key[33]);
int write_until_amount(void *buf, int amount_to_write, int f);

unsigned long quotasize = ULONG_MAX;
unsigned long quotanumber = ULONG_MAX;
// unsigned char key[33]; // the 256 bits encryption key
// unsigned char iv[17];

unsigned char *key;
unsigned char *iv;
;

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

    // Writing to a closed socket causes a SIGPIPE signal, which makes
    // the program exit. The following line inhibits this default behaviour.
    // Then, these problematic writes will simply return -1, put the EPIPE
    // in errno, and not cause an exit.
    // (cf the line with "EPIPE" in send_pkt in usrc/communication.c).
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
    err = recv_pkt(channel, &cmd);
    if (err <= 0)
    {
        // if the reception of the packet fails for any reasons, stop the program
        return 0;
    }
    // the first pkt from the server must be the credentials for login
    char *username = cmd.option1;
    User *users;
    int user_count = read_users("users.txt", &users);
    switch (cmd.cmd)
    {
    case 8:
        /* code for registering a new user*/
        //check if the user already exist
        printf("register mode\n");
        for (int i = 0; i < user_count; ++i)
        {
            if (strcmp(users[i].username, username) == 0) {
                resp.cmd = -10;
                resp.datasize = 0;
                fprintf(stderr, "The user %s\n already exist", username);
                send_pkt(channel, resp);
                return 0;
            }
        }
        generate_random_iv(iv);
        generate_random_key(key);
        char cipher_username[48];
        char *separator = ":::";
        char *nl = "\n";
        unsigned int cipher_len = encrypt(username, strlen(username), key, iv, cipher_username);
        char cipher_len_str[11];
        sprintf(cipher_len_str, "%u", cipher_len);
        int f = open("users.txt", O_WRONLY | O_APPEND | O_CREAT, 0666);
        write_until_amount(username, strlen(username) + 1, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount(cipher_len_str, strlen(cipher_len_str) + 1, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount(cipher_username, cipher_len, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount(iv, 17, f);
        write_until_amount(separator, strlen(separator), f);
        write_until_amount(nl, strlen(nl), f);
        close(f);
        resp.cmd = 8;
        resp.datasize = 32;
        memcpy(resp.data, key, 32);
        send_pkt(channel, resp);
        printf("user %s created\n", username);
        return 0;
        break;
    case 7:
        /* code for login*/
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
                if (compare_bits(users[i].crypted_username, cipher_username, crypted_username_len) == 0)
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
                        return 0;
                    }
                    logged = 1;
                    memcpy(iv, users[i].iv, 16);
                    iv[16] = '\0';
                    break; // no need to continue the for loop
                }
                perror("incorrect key\n");
            }
        }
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
            // printf("Command: %d\n", cmd.cmd);
            // printf("Data Size: %hu\n", cmd.datasize);
            // printf("Option 1: %s\n", cmd.option1);
            // printf("Option 2: %u\n", *(unsigned int *)cmd.option2);
            // printf("Data: %s\n", cmd.data);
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

#define MAX_LENGTH 1024

char *read_until_separator_or_eof(FILE *file, const char *separator, int include_separator)
{
    // Initialize a dynamic string with an initial capacity
    size_t capacity = 256;
    char *buffer = malloc(capacity);
    size_t length = 0;
    int sep_len = strlen(separator);
    int ch;

    if (!buffer)
    {
        return NULL; // Allocation failed
    }

    // Read character by character until EOF or the separator is found
    while ((ch = fgetc(file)) != EOF)
    {
        // Expand the buffer if needed
        if (length + 1 >= capacity)
        {
            capacity *= 2;
            char *new_buffer = realloc(buffer, capacity);
            if (!new_buffer)
            {
                free(buffer);
                return NULL; // Reallocation failed
            }
            buffer = new_buffer;
        }
        buffer[length++] = ch;
        buffer[length] = '\0'; // Null-terminate the current string

        // Check if the separator has been found
        if (length >= sep_len && strcmp(&buffer[length - sep_len], separator) == 0)
        {
            // Remove the separator if not included
            if (!include_separator)
                buffer[length - sep_len] = '\0';
            break;
        }
    }

    // Handle EOF without any characters read
    if (length == 0 && ch == EOF)
    {
        free(buffer);
        return NULL;
    }

    return buffer;
}

// Function to read users from a file into an array of User structures.
// Returns the number of users read or -1 on error.
int read_users(const char *filename, User **users_out)
{
    FILE *file = fopen(filename, "r"); // Attempt to open the file for reading
    printf("users.txt opened\n");
    User *users = NULL; // Pointer to the array of User structures, initially NULL
    int count = 0;      // Counter to keep track of the number of users

    if (!file)
    {
        fprintf(stderr, "Cannot open file: %s: errno %d\n", filename, errno);
        return -1; // Return -1 if the file could not be opened
    }

    while (1)
    {
        char *username, *crypted_username, *iv;
        char *crypted_username_len;
        username = read_until_separator_or_eof(file, ":::", 0);
        if (username == NULL)
            break; // End of file or a read error occurred

        crypted_username_len = read_until_separator_or_eof(file, ":::", 0);
        if (crypted_username_len == NULL)
            break; // End of file or a read error occurred

        crypted_username = read_until_separator_or_eof(file, ":::", 0);
        if (crypted_username == NULL)
            break; // Incomplete record, abort

        iv = read_until_separator_or_eof(file, ":::\n", 1);
        if (iv == NULL)
            break; // Incomplete record, abort

        // Remove the trailing separator and newline
        iv[strcspn(iv, "\n")] = 0;
        iv[strcspn(iv, ":::")] = 0;

        // Increase the count and resize the users array
        count++;
        users = (User *)realloc(users, count * sizeof(User));
        if (!users)
        {
            fprintf(stderr, "Realloc failed");
            fclose(file);
            return -1; // Return -1 if realloc failed
        }

        // Save the parsed data in the users array
        users[count - 1].username = username;
        users[count - 1].crypted_username_len = strtoul(crypted_username_len, NULL, 10);
        free(crypted_username_len);
        users[count - 1].crypted_username = crypted_username;
        users[count - 1].iv = (unsigned char *)iv;
    }
    printf("users.txt closed\n");
    fclose(file);       // Close the file
    *users_out = users; // Set the pointer to point to the newly allocated users array
    return count;       // Return the number of users read
}

// Function to free the dynamically allocated memory for an array of User structures.
void free_users(User *users, int count)
{
    for (int i = 0; i < count; ++i)
    {
        free(users[i].username);
        free(users[i].crypted_username);
        free(users[i].iv);
    }
    free(users); // Free the memory allocated for the array itself
}

int compare_bits(void *ptr1, void *ptr2, size_t n)
{
    uint8_t *bytes1 = (uint8_t *)ptr1;
    uint8_t *bytes2 = (uint8_t *)ptr2;

    size_t num_full_bytes = n / 8;
    size_t remaining_bits = n % 8;

    // Compare full bytes
    for (size_t i = 0; i < num_full_bytes; ++i)
    {
        if (bytes1[i] != bytes2[i])
        {
            return 1; // Bytes are not equal
        }
    }

    // Compare the remaining bits (if any) in the last partial byte
    if (remaining_bits != 0)
    {
        uint8_t mask = (1 << remaining_bits) - 1; // Create a mask for remaining bits
        size_t last_byte_index = num_full_bytes;
        if ((bytes1[last_byte_index] & mask) != (bytes2[last_byte_index] & mask))
        {
            return 1; // Remaining bits are not equal
        }
    }

    return 0; // All compared bits are equal
}

char *get_current_abs_path()
{
    char *cwd = NULL;
    cwd = getcwd(NULL, 0); // Pass NULL to getcwd so it allocates the buffer
    if (cwd == NULL)
    {
        perror("getcwd() error");
        return NULL;
    }
    return cwd; // Caller is responsible for freeing the memory
}

void generate_random_iv(unsigned char iv[17])
{
    // Seed the random number generator with the current time
    srand((unsigned)time(NULL));

    for (int i = 0; i < 16; ++i)
    {
        // Generate a random byte by calling rand() and narrowing the result
        iv[i] = (unsigned char)(rand() % 256);
    }
    iv[17] = '\0';
}

void generate_random_key(unsigned char key[33])
{
    // Seed the random number generator with the current time
    srand((unsigned)time(NULL));

    for (int i = 0; i < 32; ++i)
    {
        // Generate a random byte by calling rand() and narrowing the result
        key[i] = (unsigned char)(rand() % (126 - 33 + 1)) + 33;
        if (key[i] == '\\')
        {
            key[i] = '/';
        }
    }
    key[33] = '\0';
}