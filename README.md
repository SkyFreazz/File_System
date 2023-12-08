# Introduction
This project aims to design a system to store files remotely.
Our project meets the specifications of [the teacher's website].

We decided to split our GitLab repository into two branches.
* The **main branch** contains the project strictly according to the specs of the project
* The **bonus branch** contains the project plus certain additions that we will detail later in the bonus section.



Our cloud implements the following commands :
- put filename: Adds the referenced local file to the remote drive
- rm filename: Removes the referenced file from the remote drive 
- get filename localfilename: Locally stores a file available remotely
- ls: List remote files
- cat filename n: Prints the first n lines of a remote file
- cp originfilename destinationfilename: Duplicates a remote file
- quit or exit: Exits the client
- restart: Client reinitialization (reset connection)
- help: Describes the available commands


# Our group
### server
Contributions
* Nicolas LANG
    * managing the group, ensuring we were on time
    * put, cat, and cp commands
    * serverside of users handling and encryption on the bonus
    * student_server function
* Lucas DELHOMMEAU
    * rm, get, ls commands
    * student_server function
### client
* Lilian VARINOT
    * put, cat, and get commands
    * analyze_cmd.c in bonus
* Alexandre FONTAINE
    * rm, get, cp, ls commands
    * student_client in bonus


# Main version

## files organization

We decided to split each command into separate files. Files specific to the client/server are stored in a client/server folder.
We modified the `Makefile` accordingly to compile all our files.

## Communication

The network code between the client and the server is already provided. Our job was to implement the packets between the client and the server.

The communication is done thanks to the `send_pkt` and the `receive_pkt` functions.
Each packet is standardized, so we created a `struct edpkt` to represent a packet.

```c
struct edpkt {
    char cmd; // byte containing the command
    unsigned short datasize; // unsigned int 16
    char option1[32]; // 32 bytes option1
    char option2[32]; // 32 bytes option2
    char data[4027]; //data
};
```

The `int send_pkt(int channel, struct edpkt cmd)` function takes an edpkt and directly sends it to the provided channel.

The `int recv_pkt(int channel, struct edpkt* cmd)` function takes a pointer to an edpkt, as the function should be able to modify the struct to match the received packet directly.


## Server side

This side is covered by Nicolas Lang and Lucas Delhommeau.
We worked together on the student_server, and then we divided the commands like this : 
- rm, get, ls for Lucas
- put, cat, cp for Nicolas.

### student_server

We created four global variables, `quotasize`, `quotanumber`, `dirsize`, and `dirnumber` to keep track of the quota currently used.

Then, we read all the provided arguments to the server and act accordingly.
After that, we enter an infinite loop, where the server waits for the client's commands and starts the appropriate function.

### rm command

The command is relatively easy to implement due to the function "remove(char)", but we need to know the size of our file. So we first need to open our file to get his size with "lseek".
Then, if our "remove" worked, we update the quotas accordingly.

### get command

First, we open our file with "open(f)" with error handling, then with "lseek", we get the file size.
Then, we use the function "read" until we read all the data. We read a maximum amount of 4027 bytes each time and send a packet with the corresponding data and size. 

### ls command

We first need to know the total data size we have to send the names of files and their corresponding size. So we open all files to get the number of bytes, thus the number of packets, and then we open all files a second time to implement their names and size in the data of our packet. A comma separates the name files and sizes to make reading more manageable for the client.

### put command

The function starts by checking if the new file we want to create fits the quota. If not, we send the appropriate error to the client.
The rest of the function is quite straightforward.
If all our data fit in a single packet, we write the content of the data field directly to the file.
If it's a multi-packet file, we continue to receive packets and write the data to our file until we receive all the file.
For each packet, if we receive an ABORT from the client, we remove the file.

### cat command

The difficulty of this function is that we need to know the number of packets that will be needed as soon as the first packet is sent.
To avoid the creation of an enormous buffer containing all the data, we need to create two loops. The first is to count the number of bytes we will need to send, and the second is to send the actual data.

### cp command

This function is quite similar to what we did during the labs.
At the beginning, We check that the copy fits in the quota.
After that, we copy the first file into the new one. I used a buffer to store the content of a read from the original file and then directly write it to the copy. We repeat that until all the files are cloned. 



## Client side

This side is covered by Lilian Varinot and Alexandre Fontaine.
Lilian did student_client and make_cmd with Alexandre and then :
- Alexandre did rm, get, cp, ls, quit and restart
- Lilian did put, cat, get and help

The layout is slightly different when the interactive mode is enabled.

### student_client

This function is implemented to deal with the arguments provided by the user.
The user can choose the directory and the mode: analyze or interactive.
Specifying the interactive will have a different display compared to no mode.
Then, both analyze and interactive will call the `make_cmd` function.
The output of `make_cmd` will be decisive to choose between exiting the client, restarting the client, or continuing to get more commands.

### make_cmd

This function calls the functions of the different commands implemented and handles their output or errors. 

### rm command

It sends a packet containing the code of the function and the file to remove. Then, it gets an answer from the server.

### get command

It has the same logic as the server-side put function. The specific details of implementation are in the comments.

### ls command

First, we send a packet to trigger the ls command on the server to get the data.
We create a string that will be able to get all the data from the server.
Once we have all the packets, we display the data and replace commas with tabulations or new lines.
We don't have to sort anything, as the sort is done server-side with the globes.

### put command

It is the same logic as the server-side get function. The specific details of implementation are in the comments.

## Tests

We used the provided `make test` function to test our project.
Currently, when we execute the make test on a freshly cloned repository, we get

<details>
  <summary>Results</i></summary>
     
    
  ```b
Test both sides together
[OK,OK] test0_cat
[OK,OK] test0_cat_err_notfound
[OK,OK] test0_catbig
[OK,OK] test0_catbigger
[OK,OK] test0_cp
[OK,OK] test0_cp_err_exists
[OK,OK] test0_cp_err_notfound
[OK,OK] test0_get
[OK,OK] test0_get_err_exists
[OK,OK] test0_get_err_notfound
[OK,OK] test0_getbig
[OK,OK] test0_ls
[OK,OK] test0_put
[OK,OK] test0_put_err_notfound
[OK,OK] test0_putbig
[OK,OK] test0_rm
[OK,OK] test0_rm_err_notfound
[OK,OK] test1_cmd_empty_continue
[OK,OK] test1_cmd_emptyline
[OK,OK] test1_emptydir
[OK,OK] test1_err_badcmd
[OK,OK] test1_err_badcmd_continue
[OK,OK] test1_getput
[OK,OK] test1_getput_err_exists
[OK,OK] test1_longseq
[OK,OK] test1_putget
[OK,OK] test2_err_cliexists_cont
[OK,OK] test2_err_clinotfount_cont
[OK,OK] test2_err_srvexists_cont
[OK,OK] test2_err_srvnotfount_cont
[OK,OK] test3_quotanumber_cp
[OK,OK] test3_quotanumber_put
[OK,OK] test3_quotanumber_rmcp
[OK,OK] test3_quotanumber_rmput
[OK,OK] test3_quotasize_cp
[OK,OK] test3_quotasize_put
[OK,OK] test3_quotasize_rmcp
[OK,OK] test3_quotasize_rmput

Test client side w.r.t provided server
[OK,OK] test0_cat
[OK,OK] test0_cat_err_notfound
[OK,OK] test0_catbig
[OK,OK] test0_catbigger
[OK,OK] test0_cp
[OK,OK] test0_cp_err_exists
[OK,OK] test0_cp_err_notfound
[OK,OK] test0_get
[OK,OK] test0_get_err_exists
[OK,OK] test0_get_err_notfound
[OK,OK] test0_getbig
[OK,OK] test0_ls
[OK,OK] test0_put
[OK,OK] test0_put_err_notfound
[OK,OK] test0_putbig
[OK,OK] test0_rm
[OK,OK] test0_rm_err_notfound
[OK,OK] test1_cmd_empty_continue
[OK,OK] test1_cmd_emptyline
[OK,OK] test1_emptydir
[OK,OK] test1_err_badcmd
[OK,OK] test1_err_badcmd_continue
[OK,OK] test1_getput
[OK,OK] test1_getput_err_exists
[OK,OK] test1_longseq
[OK,OK] test1_putget
[OK,OK] test2_err_cliexists_cont
[OK,OK] test2_err_clinotfount_cont
[OK,OK] test2_err_srvexists_cont
[OK,OK] test2_err_srvnotfount_cont
[OK,OK] test3_quotanumber_cp
[OK,OK] test3_quotanumber_put
[OK,OK] test3_quotanumber_rmcp
[OK,OK] test3_quotanumber_rmput
[OK,OK] test3_quotasize_cp
[OK,OK] test3_quotasize_put
[OK,OK] test3_quotasize_rmcp
[OK,OK] test3_quotasize_rmput

Test server side w.r.t provided client
[OK,OK] test0_cat
[OK,OK] test0_cat_err_notfound
[OK,OK] test0_catbig
[OK,OK] test0_catbigger
[OK,OK] test0_cp
[OK,OK] test0_cp_err_exists
[OK,OK] test0_cp_err_notfound
[OK,OK] test0_get
[OK,OK] test0_get_err_exists
[OK,OK] test0_get_err_notfound
[OK,OK] test0_getbig
[OK,OK] test0_ls
[OK,OK] test0_put
[OK,OK] test0_put_err_notfound
[OK,OK] test0_putbig
[OK,OK] test0_rm
[OK,OK] test0_rm_err_notfound
[OK,OK] test1_cmd_empty_continue
[OK,OK] test1_cmd_emptyline
[OK,OK] test1_emptydir
[OK,OK] test1_err_badcmd
[OK,OK] test1_err_badcmd_continue
[OK,OK] test1_getput
[OK,OK] test1_getput_err_exists
[OK,OK] test1_longseq
[OK,OK] test1_putget
[OK,OK] test2_err_cliexists_cont
[OK,OK] test2_err_clinotfount_cont
[OK,OK] test2_err_srvexists_cont
[OK,OK] test2_err_srvnotfount_cont
[OK,OK] test3_quotanumber_cp
[OK,OK] test3_quotanumber_put
[OK,OK] test3_quotanumber_rmcp
[OK,OK] test3_quotanumber_rmput
[OK,OK] test3_quotasize_cp
[OK,OK] test3_quotasize_put
[OK,OK] test3_quotasize_rmcp
[OK,OK] test3_quotasize_rmput

Test client w.r.t buggy server
Tests with '_CHCK' suffix require human check as result is underspecified
They can be found in directory to_check
[OK,OK] seedsrv5_put_abort
[OK,OK] seedsrv8_filename_to_empty
[OK,OK] seedsrv8_pkt_size
[FAILED,OK] seedsrv14_cat0terminated_CHCK
[OK,OK] seedsrv14_getfilenamechanged
[FAILED,OK] seedsrv14_lsbaddata_CHCK
[OK,OK] seedsrv16_catincomplete_ok
[FAILED,OK] seedsrv16_lsnewline_CHCK
[OK,OK] seedsrv25_badcode
[OK,OK] seedsrv36_baderror
[FAILED,OK] seedsrv42_cattoolong_CHCK
```

</details>






# Bonuses

We coded the three proposed bonuses, but as the details of their implementation were free, we will now explain our work in detail.


  
> **NOTE:**
>We used **AES-256 encryption** to handle the encryption of files. Therefore, the library **OpenSSL** is needed to compile our work
>On EURECOM computers, the library is already installed, but if you don't have it, it can be installed on APT-based distros with `sudo apt-get install libssl-dev`


## Handling "?" and "*" in filenames

We used the glob() function to help us find pathnames matching a pattern according to the [rules used by the shell]
to summarize, this means you can use `*`, `?` and `[...]` in file names

This applies to the following commands.


| command                                       | comment                                                                                                                                                                                                                                                                                                                                |
| --------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `get pattern` or `get filename localfilename` | If you provide a pattern as the first argument of the `get` command, all files matching the pattern in the server directory are pushed to the client. However, for obvious reasons, you can't choose the local filename; the distant one is automatically used.<br>For filenames without a pattern, the old behavior continue to work. |
| `put pattern`                                 | All files matching the provided pattern are uploaded to the server.                                                                                                                                                                                                                                                                    |
| `rm pattern`                                  | All files matching the provided pattern are removed from the server.                                                                                                                                                                                                                                                                   |
### implementation
We added a layer between the reading of commands and the parsing. If we find a matching pattern in the command, we execute the command for all matching files instead of executing only one command.

>**example put**
>if our client directory contain `file1`, `file2`, `file3` and `clientsmall`.
>We ask the command `put file*`
>The logic of our code decomposes the command in `put file1`, `put file2`, and `put file3`.
>These commands are then executed using the same code as in the bonusless version.


For the `put` command, the client checks for filenames that match the pattern.
For the `get` and the `remove`, it's more complicated as the client needs to check for matching patterns on the server directory instead of the local one.
To do that, we modified the ls packet on the server. Now, if the client provides a pattern in the option1 field of the request, the server only responds with filenames matching the pattern.
Then, the client asks for the corresponding get/remove commands.

>**example get**
>if our server directory contain `file1`, `file2`, `file3` and `clientsmall`.
>We ask the command `get file*`
>The client will send a ls to the server asking for files matching `file*`.
>The server response will be `file1`, `file2` and `file3`.
>Then, the client sends these commands to the server `get file1`, `get file2`, and `get file3`.


We added the following tests to verify the correct behavior.
```
test11_bonus_gpr_star
test11_bonus_qpr_qm
test11_bonus_gpr_bracket
test11_bonus_gpr_mix
test11_bonus_error
```

## Handling login/password for users and Storing remote files in a ciphered way

We decided to implement these simultaneously as they depend on each other.

### communication

We created two new packets:

#### login

client request
| E   | D   | command / error | datasize | option 1 | option 2 | data |
| --- | --- | --------------- | -------- | -------- | -------- | ---- |
| E   | D   | 7               | 32       | username | empty    | key  |

server response

successful login
| E   | D   | command / error | datasize | option 1 | option 2 | data |
| --- | --- | --------------- | -------- | -------- | -------- | ---- |
| E   | D   | 0               | 0        | empty    | empty    |      |

username/password incorrect
| E   | D   | command / error | datasize | option 1 | option 2 | data |
| --- | --- | --------------- | -------- | -------- | -------- | ---- |
| E   | D   | -9              | 0        | empty    | empty    |      |

#### register

client request
| E   | D   | command / error | datasize | option 1 | option 2 | data |
| --- | --- | --------------- | -------- | -------- | -------- | ---- |
| E   | D   | 8               | datasize | username | empty    |      |

successful register
| E   | D   | command / error | datasize | option 1 | option 2 | data |
| --- | --- | --------------- | -------- | -------- | -------- | ---- |
| E   | D   | 8               | 32       | empty    | empty    | key  |

username already taken
| E   | D   | command / error | datasize | option 1 | option 2 | data |
| --- | --- | --------------- | -------- | -------- | -------- | ---- |
| E   | D   | -10             | 0        | empty    | empty    |      |




### server side
We modified the structure of the directory used by the server
```
.
└── EDserver
    ├── nicolas
    │   ├── serverbig
    │   ├── serverbinary
    │   └── serversmall
    └── users
```
* On the root of the server directory, there is a `users` file that contains all users
* For each user, there is a directory containing his personal files.


Personal files are encrypted using a key unique to each user. The server does not store keys.

The encryption is done using AES-256.
To do the encryption or decryption of a file, the algorithm needs a KEY and an IV.

* Key (AES-256 Key): The key is a crucial component in any encryption algorithm, and in AES-256, it is essential. AES-256 uses a 256-bit key for encryption and decryption. This means that the key used for encrypting the data must be 256 bits long.

* Initialization Vector (IV): The Initialization Vector is a random value that is used to ensure that the same plaintext does not encrypt to the same ciphertext when the same key is used multiple times. It adds an element of randomness to the encryption process. The IV is XORed with the first block of plaintext before it is encrypted. In subsequent blocks, the ciphertext of the previous block is XORed with the current plaintext block before encryption. This chaining mechanism ensures that even if the same plaintext block is encrypted with the same key, the ciphertext will be different due to the different IV or the previous ciphertext block.

The IV is stored on the server, and the key is given by the client when connecting.

When the server connects to a client, it expects to receive a register or login packet from the client.
If not, the server sends a code -9 to the client and closes the connection.

When the server receives a login request from the client, it must check that the key provided by the client is correct and that the user exists.
Existing users are stored in the file `users`
For each user, the file contains the username, the IV corresponding to the user, and the username encrypted using the user's KEY and IV.
To successfully connect a user, the server compares the encrypted username to the one he gets with the key provided by the client.



#### the encryption 
We wanted only to rewrite some functions in order to achieve the encryption of files.
Our idea was to rewrite the `open` and the `close` function.
We wrote the `encode_open` and the `encode_close` functions.

Typically, the `open(const char *pathname, int flags)` function returns the file descriptor of the file using the provided pathname. 
In our `encode_open(const char *pathname, int flags)` function, instead, we return the file descriptor of a temporary file.
If we open the file with the flag `O_RDONLY`, our function will decrypt the original file and put the decrypted version in the temporary file.
If we open the file with the flag `O_WRONLY`, our function will return the temporary file descriptor. Indeed, our project has no append to file, so if we open a file in write-only, it is always empty, so we do not need to decrypt anything.

The `encode_close(int fd, const char *pathname)` replaces the normal close function.
The temporary file is encrypted, and the encrypted version is put at the provided `pathname`.

The encryption code is in the `cypher.c` file.

### client side

The argument ` -login [username] [key]` must be added to the client to start the program.
There is also a `-register [username]` to create a new user. The key is generated by the server and given to the client.

The client starts by sending a login packet to the server. In case of a successful login, the program continues normally. 

If the user does not provide credentials, there is an interactive way to register and log in (in the interactive mode).

### Known limitations

We are well aware that our encryption system isn't really secure as we identified some key vulnerabilities in our implementations. However, we couldn't do better as we didn't have access to the network code and had limited time.

Here is a list of some flaws in our implementation
* **The data in packets is sent in clear text**
In a real encrypted system, we believe that the server shouldn't be able to have access to the decrypted data, but in our case, the server needed access to the decrypted data, for example, for the cat command.
* **The data is vulnerable when the client is connected**
In our system, the KEY to decrypt the data isn't stored on the server. However, when a client provides a KEY to the server, the server keeps it as long as the client remains connected. Indeed, the server needs the key to decrypt or encrypt files.
* **The data is vulnerable before encryption when it is in the temporary file**
As explained above, when a file is "open", its content is stored in plain text.
* **The IV for AES-256 should be unique for each file, not for each user.**
In a perfect implementation of AES-256, the IV should be unique to each file. However, due to time constraints, in our server, the IV is different for each user but the same for each file of a given user.


## Tests

We wrote eight new tests to test our bonuses:
```
test11_bonus_gpr_star
test11_bonus_qpr_qm
test11_bonus_gpr_bracket
test11_bonus_gpr_mix
test11_bonus_error
test0_help
test0_quit
test0_restart
```

We also had to modify the Makefile of the test to handle the login.
We did not write any automatic test to try registering a new user as it would have needed a complete rewrite of the Makefile, and we did not have the time to do it.

We removed the part that tested our client with the provided server or our server with the provided client, as it would not work with our bonuses.

To manually test the cloud, a user Nicolas is already created with the key W},sCc?iFJ/lR;'rPwe,_R<yMz3^P3w(

Thus, admitting the current directory is EDclient directory, The following command could be used to connect to the server: `./client localhost 49152 -login nicolas "W},sCc?iFJ/lR;'rPwe,_R<yMz3^P3w("`

# Conclusion

We are satisfied with the outcome of our project since our initial goal was to do all the bonuses, and we have achieved it.
Regarding points for improvement, we could have planned our work better to enable us to manage our time better.

This project has enabled us to make good progress in C. We were rather late in discovering certain functions such as `realloc`, `strtok` or `strcspn`. With them, we could have produced better code, or at least simpler code, in certain functions of our project.

[the teacher's website]: https://perso.telecom-paristech.fr/apvrille/BasicOS/project.html
[rules used by the shell]: https://man7.org/linux/man-pages/man7/glob.7.html
