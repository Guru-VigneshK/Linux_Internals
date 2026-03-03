#include "common.h"

#define SERVER_IP_ADDRESS "152.168.32.20" // INADDR_ANY //
#define SERVER_PORT 6500

int sock_fd;
log user;

void handler()
{
    packet chat;
    strcpy(chat.send, user.username);
    strcpy(chat.recv, "Logout");
    chat.option = 3;
    send(sock_fd, &chat, sizeof(packet), 0);
    printf("User logged out\n");
    close(sock_fd);
    exit(0);
}

void *reciver(void *rec)
{
    while (1)
    {
        int ret = recv(sock_fd, (void *)rec, 100, 0);
        // printf("%d\n", ret);
        printf("\n%s sent a msg : %s\n", ((packet *)rec)->send, ((packet *)rec)->msg);
        if(((packet*)rec)->option == -1)
        {
            close(sock_fd);
            exit(0);
        } 
        printf("1. Single\n2.Group\n3.Exit\n");
        fflush(stdout);
    }
}

int main()
{
    struct sockaddr_in serv_addr;
    /* Create a client socket */
    if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("Error: Could not create socket\n");
        return 1;
    }

    /* Populate it with server's address details */
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    serv_addr.sin_addr.s_addr = inet_addr(SERVER_IP_ADDRESS);

    if (connect(sock_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1)
    {
        perror("connect");
        printf("Error connecting to server\n");
        exit(1);
    }
    else
        printf("Connection successful %d\n", sock_fd);

    /* Get the option from client */
    printf("Enter Option:\n1) Login\n2) Register");
    scanf("%d", &(user.option));

    printf("Enter Username : ");
    scanf("%s", user.username);

    printf("Enter Password: ");
    scanf("%s", user.password);

    /* Send the option to server */
    int ret = send(sock_fd, (void *)&user, sizeof(user), 0);

    char msg[50];
    if (ret > 0)
    {
        recv(sock_fd, (void *)msg, sizeof(msg), 0);
        printf("%s\n", msg);
    }
    else
        printf("Error: Message send\n");

    if (((strcmp(msg, "Login successfully") == 0)) || (strcmp(msg, "New user added to database") == 0))
    {
        signal(SIGINT, handler);
        strcpy(msg, "online user");
        send(sock_fd, (void *)msg, sizeof(msg), 0);
        printf("%s:\n", "Online users");
        recv(sock_fd, (void *)msg, sizeof(msg), 0);
        while (strcmp(msg, "Done") != 0)
        {
            printf("User %s is Online\n", msg);
            recv(sock_fd, (void *)msg, sizeof(msg), 0);
        }
        packet chat, rec;
        pthread_t tid;
        pthread_create(&tid, NULL, reciver, &rec);
        do
        {
            bzero(&chat, 100);
            printf("1. Single\n2.Group\n3.Exit\n");
            scanf("%d", &chat.option);

            strcpy(chat.send, user.username);
            switch (chat.option)
            {
            case 1:
                printf("Single user chat\nEnter username : ");
                scanf(" %[^\n]", chat.recv);
                printf("Enter msg : ");
                scanf(" %[^\n]", chat.msg);
                break;
            case 2:
                printf("Group user chat\nEnter msg : ");
                scanf(" %[^\n]", chat.msg);
                strcpy(chat.recv, "Group");
                break;
            case 3:
                printf("Logout");
                strcpy(chat.recv, "Logout");
                break;
            }
            send(sock_fd, (void *)&chat, 100, 0);
        } while (chat.option != 3);
    }
    else
        send(sock_fd, (void *)msg, sizeof(msg), 0);
    close(sock_fd);
}
