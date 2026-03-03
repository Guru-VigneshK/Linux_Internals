#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>

typedef struct _log
{
    int option;
    char password[100];
    char username[200];
} log;

typedef struct _packet
{
    char send[230];
    char recv[230];
    int option;
    char msg[500];
} packet;