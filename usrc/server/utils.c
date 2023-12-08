#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h> 
#include <time.h>

#include "../../uinclude/server/utils.h"


#define MAX_LENGTH 1024


/* Does the same as the write function but always write amount_to_write
 * characters
 */
int write_until_amount(char *buf, int amount_to_write, int f) {
    int amount_written = 0;
    int written;
    while (amount_written < amount_to_write) {
        written = write(f, buf+amount_written, amount_to_write-amount_written);
        if (written <= 0) {
            fprintf(stderr, "error %d during write", errno);
            return written;
        }
        amount_written += written;
    }
    return 1;
}

/* read in a file until it find a separator or an EOF
 */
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

/* compare 2 arrays of bites***
* return 0 if they are equal
*/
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
    cwd = (char *)getcwd(NULL, 0); // Pass NULL to getcwd so it allocates the buffer
    if (cwd == NULL)
    {
        perror("getcwd() error");
        return NULL;
    }
    return cwd; 
}

/* generate a random IV of 16 bytes
 * The IV can contain any ascii character
 */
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


/* generate a random KEY of 32 bytes
 * The KEY can contain any ascii character except " and \
 */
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