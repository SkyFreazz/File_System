// --------------------------------------------------
//  EXAMPLE.  to replace by your project code        |
// --------------------------------------------------
/* In the example the client analyzes command lines provided by the user
 * by way of the provided parse_commandline function. Then it sends
 * the command line elements to the server which prints them to its terminal.
 * The example packet format (different from the one of the subject) is
 *    ----------------------------------------
 *   | nb | command | parameter1 | parameter2 |
 *    ----------------------------------------
 * where
 * - nb (1 byte) is 0, 1 or 2, the number of parameters,
 * - command (16 bytes) is a (null-terminated) string
 * - parameter1 (32 bytes) is a (null-terminated) string
 * - parameter2 (32 bytes) is a (null-terminated) string
 * irrelevant parameters are not sent
 * (w.r.t nb, depending of the command )
 */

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
#include "../uinclude/client/make_cmd.h"
#include "../uinclude/client/putc.h"

#include <sys/stat.h>

// !! This is the function you must implement for your proje'c't
// here we provide an implementation related to the example, not
// to the project... return 0 to exit or another value to restart
// the client.

int isDir(const char *fileName)
{
    struct stat path;

    stat(fileName, &path);

    return !S_ISREG(path.st_mode);
}

int student_client(int channel, int argc, char *argv[])
{
    // Writing to a closed socket causes a SIGPIPE signal, which makes
    // the program exit. The following line inhibits this default behaviour.
    // Then, these problematic writes will simply return -1 with the EPIPE
    // error in errno and not cause an exit.
    // (cf the line with "EPIPE" in send_pkt in usrc/communication.c).
    signal(SIGPIPE, SIG_IGN);

    int interactive = 0;
    int analyze = 0;
    char *analyze_str;
    char *dir;

    // starting args
    for (int i = 0; i < argc; i++)
    {
        if (argv[i][0] == '-')
        {
            if (strcmp(argv[i], "-interactive") == 0)
            {
                interactive = 1;
            }
            else if (strcmp(argv[i], "-analyze") == 0)
            {
                analyze = 1;
                analyze_str = argv[i + 1];
            }
            else if (strcmp(argv[i], "-directory") == 0)
            {
                dir = argv[i + 1];
                if (!isDir(dir))
                {
                    fprintf(stderr, "%s is not a directory\n", dir);
                    exit(0);
                }
                chdir(dir);
            }
            else
            {
                fprintf(stderr, "Unknown option %s\n", argv[i]);
            }
        }
    }

    if (analyze == 1)
    {
        // procedure to open the file
        int in_fd;
        int reader;

        if ((in_fd = open(analyze_str, O_RDONLY | O_SYNC, 00644)) < 0)
        {
            fprintf(stderr, "Could not open the file %s\n", analyze_str);
            return 0;
        }

        int size = lseek(in_fd, 0, SEEK_END);
        lseek(in_fd, 0, SEEK_SET);

        char *list_cmd = malloc(size * sizeof(char));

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
            list_cmd[i] = '\n';
            int ret = make_cmd(cmd, channel);
            if (ret == 0 || ret == 1)
            {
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

    if (interactive == 1)
    {
        int MAXSTR = 100;
        char userStr[MAXSTR];
        printf("$ ED command > ");
        while (fgets(userStr, MAXSTR, stdin) != NULL)
        {
            int ret = make_cmd(userStr, channel);
            if (ret == 0 || ret == 1)
            {
                return ret;
            }
            printf("$ ED command > ");
        }
    }

    if (analyze == 0 && interactive == 0)
    {
        int MAXSTR = 100;
        char userStr[MAXSTR];
        while (fgets(userStr, MAXSTR, stdin) != NULL)
        {
            int ret = make_cmd(userStr, channel);
            if (ret == 0 || ret == 1)
            {
                return ret;
            }
        }
    }
    return 0;
}
