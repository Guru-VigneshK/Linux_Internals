#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>

#define PIPE_STATUS 1
#define PIPE_CHAT 2
#define PIPE_LOGOUT 3

typedef struct _log
{
    int option;
    char password[100];
    char username[200];
} log;

typedef struct _Status
{
    int sock_fd;
    struct _Status *next;
    char username[200];
} status;

typedef struct _packet
{
    char send[230];
    char recv[230];
    int option;
    char msg[500];
} packet;

typedef union
{
    status st;
    packet pkt;
} pipe_data;

typedef struct
{
    int type;       // PIPE_STATUS or PIPE_CHAT or PIPE_LOGOUT
    pipe_data data; // union
} pipe_msg;
