#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <openssl/conf.h>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <string.h>

#include "../../uinclude/server/cipher.h"

/* A 256 bit key */
extern unsigned char *key;

/* A 128 bit IV */
extern unsigned char *iv;

const unsigned int BUF_SIZE = 4096;

void handleErrors(void);

int encode_open(const char *pathname, int flags)
{
    printf("flags test: %d\n", flags);
    int f;
    f = open(pathname, flags, 0666);
    if (f <= 0)
    {
        return f;
    }
    close(f);
    int nf = open("/tmp/", O_TMPFILE | O_RDWR | O_EXCL, 0666);
    // int nf = open("tmp.txt", O_CREAT | O_RDWR, 0666);
    printf("fucking shit: %d\n", errno);
    if ((flags == 0))
    {
        // read only mod
        printf("eopen: read only mod\n");
        f = open(pathname, O_RDONLY);
        // decrypt f >> nf
        int err = decrypt_file(f, nf, key, iv);
        if (err == -1) {
            printf("unable de decrypt file\n");
            close(f);
            return -1;
        }
        fcntl(nf, F_SETFL, flags);
        return nf;
    }
    if ((flags & O_WRONLY))
    {
        // write only mod
        // we are gonna assume that the file is empty even if it's not true, it is always the case in our project.
        fcntl(nf, F_SETFL, flags);
        printf("return nf\n");
        return nf;
    }
    close(nf);
    return -1;
}

int encode_close(int fd, const char *pathname)
{
    int flags = fcntl(fd, F_GETFL);
    if ((flags == 0))
    {
        // the file was opened in read only, the encrypted file doesn't need update
        printf("close RDONLY\n");
        return close(fd);
    }
    else
    {
        // the file was open in write mode, the encrypted file need update
        printf("close encrypt\n");
        fcntl(fd, O_RDONLY);
        int f = open(pathname, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        // encrypt fd >> f
        encrypt_file(fd, f, key, iv);
        close(f);
        return close(fd);
    }
}

/*int main() {

    //int f = eopen("test.txt", O_WRONLY | O_CREAT);
    //char *text = "Les pommes de terre sont cuites";
    //printf("fd: %d\n", f);
    //write(f, text, strlen(text));

    int f = eopen("test.txt", O_RDONLY);

    char text[200];
    read(f, text, 200);
    printf("%s", text);
    eclose(f, "test.txt");
    return 0;
}*/

void handleErrors(void)
{
    printf("errrrrrrror\n");
    ERR_print_errors_fp(stderr);
    //abort();
}

int encrypt_file(int sfd, int dfd, unsigned char *key, unsigned char *iv)
{
    printf("encrypt file\n");
    char *buf = malloc(BUF_SIZE * sizeof(char));
    char *cip_buf = malloc(BUF_SIZE + 17 * sizeof(char));
    int readb, ciphertext_len, to_write, written;
    unsigned int total_read = 0;
    int filesize = lseek(sfd, 0, SEEK_END);
    lseek(sfd, 0, SEEK_SET);
    printf("filesize: %d\n", filesize);
    while ((readb = read(sfd, buf, BUF_SIZE)) > 0)
    {
        printf("%d \n", readb);
        if (readb == -1)
        {
            fprintf(stderr, "errno: %d\n", errno);
            return -1;
        }
        while (readb < BUF_SIZE && total_read + readb < filesize)
        {
            printf("readb: %d\n", readb);
            readb += read(sfd, buf + readb, BUF_SIZE - readb);
        }
        printf("readb: %d", readb);
        ciphertext_len = encrypt(buf, readb, key, iv, cip_buf);
        printf("%d\n", ciphertext_len);
        to_write = ciphertext_len;
        while (to_write > 0)
        {
            written = write(dfd, cip_buf + ciphertext_len - to_write, to_write);
            if (written <= 0)
            {
                fprintf(stderr, "errno: %d\n", errno);
                return -1;
            }
            to_write -= written;
        }
        total_read += readb;
    }
    return 0;
    free(buf);
    free(cip_buf);
}

int decrypt_file(int sfd, int dfd, unsigned char *key, unsigned char *iv)
{
    
    printf("decrypt file\n");
    char *buf = malloc(BUF_SIZE * sizeof(char));
    char *cip_buf = malloc(BUF_SIZE + 16 * sizeof(char));
    int filesize = lseek(sfd, 0, SEEK_END);
    lseek(sfd, 0, SEEK_SET);
    int readb, to_write, written, plaintext_len;
    int total_read = 0;
    while ((readb = read(sfd, cip_buf, BUF_SIZE + 16)) > 0)
    {
        if (readb == -1)
        {
            fprintf(stderr, "errno: %d\n", errno);
            return -1;
        }
        while (readb < BUF_SIZE + 16 && total_read + readb < filesize)
        {
            readb += read(sfd, cip_buf + readb, BUF_SIZE + 16 - readb);
        }

        plaintext_len = decrypt(cip_buf, readb, key, iv, buf);
        if (plaintext_len == -1) {
            return -1;
        }
        to_write = plaintext_len;
        while (to_write > 0)
        {
            written = write(dfd, buf + plaintext_len - to_write, to_write);
            if (written <= 0)
            {
                fprintf(stderr, "errno: %d\n", errno);
                return -1;
            }
            to_write -= written;
        }
        total_read += readb;
    }
    lseek(dfd, 0, SEEK_SET);
    return 0;
}

int encrypt(char *plaintext, int plaintext_len, unsigned char *key,
            unsigned char *iv, char *ciphertext)
{
    EVP_CIPHER_CTX *ctx;
    int len;

    int ciphertext_len;

    /* Create and initialise the context */
    if (!(ctx = EVP_CIPHER_CTX_new()))
        handleErrors();

    /*
     * Initialise the encryption operation. IMPORTANT - ensure you use a key
     * and IV size appropriate for your cipher
     * In this example we are using 256 bit AES (i.e. a 256 bit key). The
     * IV size for *most* modes is the same as the block size. For AES this
     * is 128 bits
     */
    if (1 != EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv))
        handleErrors();

    /*
     * Provide the message to be encrypted, and obtain the encrypted output.
     * EVP_EncryptUpdate can be called multiple times if necessary
     */
    if (1 != EVP_EncryptUpdate(ctx, (unsigned char *)ciphertext, &len, (unsigned char *)plaintext, plaintext_len))
        handleErrors();
    ciphertext_len = len;

    /*
     * Finalise the encryption. Further ciphertext bytes may be written at
     * this stage.
     */
    if (1 != EVP_EncryptFinal_ex(ctx, (unsigned char *)ciphertext + len, &len))
        handleErrors();
    ciphertext_len += len;

    /* Clean up */
    EVP_CIPHER_CTX_free(ctx);

    return ciphertext_len;
}

int decrypt(char *ciphertext, int ciphertext_len, unsigned char *key,
            unsigned char *iv, char *plaintext)
{
    printf("decrypt\n");
    EVP_CIPHER_CTX *ctx;

    int len;

    int plaintext_len;

    /* Create and initialise the context */
    if (!(ctx = EVP_CIPHER_CTX_new())) {
        printf("decryption error 1\n");
        handleErrors();
    }

    /*
     * Initialise the decryption operation. IMPORTANT - ensure you use a key
     * and IV size appropriate for your cipher
     * In this example we are using 256 bit AES (i.e. a 256 bit key). The
     * IV size for *most* modes is the same as the block size. For AES this
     * is 128 bits
     */
    if (1 != EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv)) {
        printf("decryption error 1\n");
        handleErrors();
    }

    /*
     * Provide the message to be decrypted, and obtain the plaintext output.
     * EVP_DecryptUpdate can be called multiple times if necessary.
     */
    if (1 != EVP_DecryptUpdate(ctx, (unsigned char *)plaintext, &len, (unsigned char *)ciphertext, ciphertext_len))
    {
        printf("decryption error\n");
        handleErrors();
        return -1;
    }
    plaintext_len = len;

    /*
     * Finalise the decryption. Further plaintext bytes may be written at
     * this stage.
     */
    if (1 != EVP_DecryptFinal_ex(ctx, (unsigned char *)plaintext + len, &len)) {
        printf("decryption error 1\n");
        handleErrors();
        return -1;

    }
    plaintext_len += len;

    /* Clean up */
    EVP_CIPHER_CTX_free(ctx);

    return plaintext_len;
}
