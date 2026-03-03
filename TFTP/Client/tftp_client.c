#include "tftp.h"
#include "tftp_client.h"

int bytes;
int main() {
    system("clear");
    char ip[20];
    tftp_client_t client;
    memset(&client, 0, sizeof(client));  // Initialize client structure
    bytes = 512;
    int option;
    // Main loop for command-line interface
    do
    {
        printf("Choose the option:\n1. Connect\n2. Get\n3. Put\n4. Mode\n5. Bye/quit\nEnter the option : ");
        scanf("%d", &option);
        switch(option)
        {
            case 1:
            //Connect to server
                connect_to_server(&client, ip, PORT);
                break;

            case 2:
            //Get file from server
            char filename[50];
                get_file(&client, filename);
                break;

            case 3:
            //Put file to server
            //char filename[50];
                put_file(&client, filename);
                break;

            case 4:
            //Change mode
                Change_mode(&client);
                break;

            case 5:
            //Terminate the execution
                disconnect(&client);
                break;

            default :
            printf("Invalid option\n");
        }
    }while(option != 5);

    return 0;
}

// Function to process commands

// This function is to initialize socket with given server IP, no packets sent to server in this function
void connect_to_server(tftp_client_t *client, char *ip, int port) 
{
    printf("Enter the Server IP address : ");
    scanf("%s", ip);

    // Create UDP socket
    if((client -> sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("");
        return ;
    }

    // Set socket timeout option

    // Set up server address
    client -> server_addr.sin_family = AF_INET;
    client -> server_addr.sin_port = htons(port);
    client -> server_addr.sin_addr.s_addr = inet_addr(ip);
    char msg[50] = "Connected to client";
    sendto(client -> sock_fd, msg, sizeof(msg), 0, (struct sockaddr *) &client -> server_addr, sizeof(client -> server_addr));
}

void put_file(tftp_client_t *client, char *filename) {

    printf("Enter the File name to put : ");
    scanf("%s", filename);
    send_request(client -> sock_fd, client -> server_addr, filename, 2);
    return;
    // Send WRQ request and send file

}

void get_file(tftp_client_t *client, char *filename) {
    printf("Enter the File name to get : ");
    scanf("%s", filename);
    receive_request(client -> sock_fd, client -> server_addr, filename, 1);
    return;
    // Send RRQ and recive file 
  
}

void disconnect(tftp_client_t *client) {
    tftp_packet packet;
    packet.opcode = 0;
    sendto(client -> sock_fd, &packet, sizeof(packet), 0, (struct sockaddr *)&(client -> server_addr), sizeof(struct sockaddr_in));
    close(client -> sock_fd);
    printf("Client is exiting\n");
    exit(0);
    // close fd
   
}
void send_request(int sockfd, struct sockaddr_in server_addr, char *filename, int opcode)
{
    int fd = open(filename, O_CREAT | O_EXCL | O_RDONLY, 0644);
    if(errno != EEXIST)
    {
        remove(filename);
        printf("Entered file is not present\n");
        return;
    }
    fd = open(filename, O_RDONLY);
    
    tftp_packet packet;
    memset(&packet, 0, sizeof(packet));
    packet.opcode = opcode;
    strcpy(packet.body.request.filename, filename);
    sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

    int ret = 1, len;
    tftp_packet d_packet, ack;
    d_packet.body.data_packet.block_number = 0;
    do{
        memset(d_packet.body.data_packet.data, 0, sizeof(d_packet.body.data_packet.data));
        if(bytes)
            ret = read(fd, d_packet.body.data_packet.data, bytes);
        else
        {
            printf("Bytes is 0\n");
            char buff[512] = {0};
            for(int i = 0; ret == 1 && i < 512; i++)
            {
                ret = read(fd, &buff[i], 1);
                if(buff[i] == '\n')
                {
                    buff[i++] = '\r';
                    buff[i] = '\n';
                }
            }
            strcpy(d_packet.body.data_packet.data, buff);
            printf("Data : %s\n", d_packet.body.data_packet.data);
        }
        sendto(sockfd, &d_packet, sizeof(d_packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));
        
        printf("Data send : %s\n", d_packet.body.data_packet.data);
        recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)&server_addr, &len);
        (d_packet.body.data_packet.block_number)++;
    }while((ret == bytes && bytes) || (bytes == 0 && ret == 1));
    printf("%d packet sended\n", d_packet.body.data_packet.block_number);
return ;
}

void receive_request(int sockfd, struct sockaddr_in server_addr, char *filename, int opcode)
{
    int len, fd, ret;
    tftp_packet packet, ack;
    packet.opcode = opcode;
    strcpy(packet.body.request.filename, filename);
    sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));
    recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr *)&server_addr, &len);
    printf("Ack %d\n", ack.body.ack_packet.block_number);
    if(ack.body.ack_packet.block_number)
    {
        printf("Entered file is not available in server\n");
        return;
    }
    
    fd = open(filename, O_CREAT | O_EXCL | O_WRONLY, 0644);
    if(errno == EEXIST)
        fd = open(filename, O_TRUNC | O_WRONLY, 0644);

        printf("File %s is opened\n", filename);
    tftp_packet d_packet;
    do{
        printf("%d\n", ack.body.ack_packet.block_number);
        recvfrom(sockfd, &d_packet, sizeof(d_packet), 0, (struct sockaddr* )&server_addr, &len);
        ret = write(fd, d_packet.body.data_packet.data, strlen(d_packet.body.data_packet.data));
        printf("Data recv from server : %s\n", d_packet.body.data_packet.data);
        ack.body.ack_packet.block_number = d_packet.body.data_packet.block_number;
        sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr* )&server_addr, sizeof(ack));
    }while(ret ==  bytes || !bytes & ret == 512);
    return;
}

void Change_mode(tftp_client_t *client)
{

    int opt;
    printf("Choose mode\n1. octet (512 bytes)\n2. netascii (1 byte)\n3. mail (\\r\\n))\nEnter : ");
    scanf("%d", &opt);
    if(opt > 0 && opt < 4)
    {
        tftp_packet packet;
        packet.opcode = 4;
        packet.body.request.mode = opt;
        sendto(client -> sock_fd, &packet, sizeof(packet), 0, (struct sockaddr *)&client -> server_addr, sizeof(client -> server_addr));
        if(opt == 1)
            bytes = 512;
        else if(opt == 2)
            bytes = 1;
        else
            bytes = 0;
    }
    else
        printf("Invalid option mode not changed\n");
}
