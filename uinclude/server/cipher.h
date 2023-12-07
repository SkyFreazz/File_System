#ifndef CIPHER_H
#define CIPHER_H

int encrypt_file(int sfd, int dfd, unsigned char *key, unsigned char *iv);
int decrypt_file(int sfd, int dfd, unsigned char *key, unsigned char *iv);
int encrypt(char *plaintext, int plaintext_len, unsigned char *key,
            unsigned char *iv, char *ciphertext);
int decrypt(char *ciphertext, int ciphertext_len, unsigned char *key,
            unsigned char *iv, char *plaintext);
int encode_open(const char *pathname, int flags);
int encode_close(int fd, const char *pathname);
#endif