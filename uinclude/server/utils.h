#ifndef UTILS_H
#define UTILS_H
#include <stdio.h>
typedef struct
{
    char *username; // Plain text username
    unsigned int crypted_username_len;
    char *crypted_username; // Encrypted username with the client's key
    unsigned char *iv;      // Initialization Vector used during the encryption
} User;


int write_until_amount(char *buf, int amount_to_write, int f);
int read_users(const char *filename, User **users_out);
void free_users(User *users, int count);
int compare_bits(void *ptr1, void *ptr2, size_t n);
char *get_current_abs_path();
void generate_random_iv(unsigned char iv[17]);
void generate_random_key(unsigned char key[33]);

#endif