#include "common.h"

/* Change SERVER_IP to appropriate values */
#define SERVER_IP INADDR_ANY
#define SERVER_PORT 6500
#define SERVER_LENGTH 50

status *head;
int pip[2];

void handler()
{
    packet chat;
    chat.option = -1;
    strcpy(chat.send, "Server");
    strcpy(chat.msg, "Server crashed...");
    status *temp = head;
    while (temp)
    {
        send(temp->sock_fd, &chat, sizeof(packet), 0);
        close(temp->sock_fd);
        temp = temp -> next;
    }
    printf("Server crash!!!\n");
    exit(0);
}
void insert_status(status user)
{
    status *new = malloc(sizeof(status));
    *new = user;
    new->next = head;
    head = new;
}

void user_list(char *username, int data_sock_fd)
{
    status *temp = head;
    packet msg;
    strcpy(msg.send, "Server");
    strcpy(msg.msg, username);
    strcat(msg.msg, " is Online");
    msg.option = 0;
    while (temp)
    {
        send(data_sock_fd, (void *)temp->username, 20, 0);
        send(temp->sock_fd, (void *)&msg, 100, 0);
        temp = temp->next;
    }
    send(data_sock_fd, (void *)"Done", 20, 0);
}

void *Reciever(void *arg)
{
    packet *chat;
    while (1)
    {
        pipe_msg msg;

        int ret = read(pip[0], &msg, sizeof(msg));
        if (ret <= 0)
        {
            perror("pipe read");
            continue;
        }

        status *temp = head;
        if (msg.type == PIPE_STATUS)
        {
            user_list(msg.data.st.username, msg.data.st.sock_fd);
            insert_status(msg.data.st);
        }
        else if (msg.type == PIPE_LOGOUT)
        {
            status *prev = NULL;
            while (temp)
            {
                if (strcmp(temp->username, msg.data.st.username) == 0)
                {
                    if (prev)
                        prev->next = temp->next;
                    else
                        head = temp->next;
                    free(temp);
                    break;
                }
                prev = temp;
                temp = temp->next;
            }
            packet logout_msg;
            strcpy(logout_msg.send, "Server");
            strcpy(logout_msg.msg, msg.data.st.username);
            strcat(logout_msg.msg, " is Offline");
            logout_msg.option = 0;

            temp = head;
            while (temp)
            {
                send(temp->sock_fd, (void *)&logout_msg, 100, 0);
                temp = temp->next;
            }
        }
        else if (msg.type == PIPE_CHAT)
        {
            packet *chat = &msg.data.pkt;
            if (chat->option == 1)
                while (temp)
                {
                    if (strcmp(temp->username, chat->recv) == 0)
                    {
                        int ret = send(temp->sock_fd, (void *)chat, 100, 0);
                        printf("sent: %d %d\n", ret, temp->sock_fd);
                        break;
                    }
                    temp = temp->next;
                }
            else if (chat->option == 2)
                while (temp)
                {
                    if ((strcmp(temp->username, chat->send) != 0))
                    {
                        int ret = send(temp->sock_fd, (void *)chat, 100, 0);
                        printf("sent: %d %d\n", ret, temp->sock_fd);
                    }
                    temp = temp->next;
                }
        }
    }
}

int main()
{
    int sock_fd, pid;
    struct sockaddr_in serv_addr;
    log user;
    printf("TCP_CHAT_ROOM_SERVER: Concurrent server is waiting...\n");
    signal(SIGINT, handler);
    /* Create a TCP socket */
    /* This first socket is control connection, all clients connect here */
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);

    printf("%d\n", getpid());
    /* Bind it to a particular IP address & port) */
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = SERVER_IP;
    serv_addr.sin_port = htons(SERVER_PORT);

    bind(sock_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr));

    /* Wait and listen for incoming connections */
    listen(sock_fd, SERVER_LENGTH);

    if (pipe(pip) == -1)
    {
        perror("pipe");
        exit(1);
    }

    /* Get into infinite loop as this is a server */
    while (1)
    {
        /* If there are any, accept and create a new data socket */
        /* Accept returns means TCP threeway handshake (SYN-ACK-SYN) successful
           The new socket (second socket) is data connecion. For every client
           now we need to fork a child in order to handle separate connections */
        int data_sock_fd = accept(sock_fd, (struct sockaddr *)NULL, NULL);

        pid = fork();
        /* Let the child handle data connection */
        if (pid == 0)
        {
            close(pip[0]);
            printf("New client!!! awaiting for input from client\n");

            /* Try to get some actual data from client */
            /* TODO: Instead of simple string pass a structure to get a real feel of
               each client passing different type of data */
            recv(data_sock_fd, (void *)&user, sizeof(user), 0);

            /* Print the data received from client */
            printf("Here is the client data: \nusername : %s\npassword : %s\noption : %d\n", user.username, user.password, user.option);

            int fd = open("database.txt", O_RDWR | O_APPEND | O_CREAT);
            if (fd == -1)
            {
                printf("File not exist\n");
                exit(0);
            }

            int temp_fd = dup2(1, 10);
            dup2(fd, 0);

            char name[10][20], pass[10][10];
            int i = 0;
            while (scanf("%[^,],%[^\n]\n", name[i], pass[i]) > 0)
                i++;
            dup2(temp_fd, 0);

            char msg[50];
            for (int j = 0; j < i; j++)
            {
                if (strcmp(name[j], user.username) == 0)
                {
                    if (user.option == 2) // Register
                    {
                        strcpy(msg, "Error: User name already exist");
                        send(data_sock_fd, (void *)msg, 50, 0);
                        return 0;
                    }
                    if (strcmp(pass[j], user.password)) // Login
                    {
                        strcpy(msg, "Incorrect password");
                        send(data_sock_fd, (void *)msg, 50, 0);
                        return 0;
                    }
                    strcpy(msg, "Login successfully");
                    user.option = 0;
                }
            }

            if (user.option == 2) // Register
            {
                int bkp = dup2(1, 10);
                dup2(fd, 1);
                printf("%s,%s\n", user.username, user.password);
                fflush(stdout);
                dup2(bkp, 1);
                strcpy(msg, "New user added to database");
            }
            else if (user.option == 1) // Login
            {
                strcpy(msg, "Error: User Not found");
                send(data_sock_fd, (void *)msg, 50, 0);
            }

            send(data_sock_fd, (void *)msg, 50, 0);
            recv(data_sock_fd, (void *)msg, 50, 0);
            if (strcmp(msg, "online user") == 0)
            {
                pipe_msg msg;

                msg.type = PIPE_STATUS;
                msg.data.st.sock_fd = data_sock_fd;
                msg.data.st.next = NULL;
                strcpy(msg.data.st.username, user.username);

                int ret = write(pip[1], &msg, sizeof(msg));
            }
            else
            {
                close(sock_fd);
                exit(0);
            }
            packet chat;
            while (1)
            {
                recv(data_sock_fd, (void *)&chat, 100, 0);
                pipe_msg msg;
                if (chat.option == 3)
                {
                    msg.type = PIPE_LOGOUT;
                    strcpy(msg.data.st.username, user.username);
                    write(pip[1], &msg, sizeof(msg));

                    /* Close the data socket now */
                    printf("%s user logged out\n", user.username);
                    close(data_sock_fd);

                    /* Let the child exit, its done its job now */
                    exit(0);
                }
                msg.type = PIPE_CHAT;
                msg.data.pkt = chat;

                write(pip[1], &msg, sizeof(msg));
            }
        }
        else if (pid < 0)
        {
            perror("Fork error");
            exit(1);
        }
        else
        {
            pthread_t tid;
            pthread_create(&tid, NULL, Reciever, NULL);
        }
    }

    /* It doesn't get here, incase it gets close the control socket */
    close(sock_fd);
}
