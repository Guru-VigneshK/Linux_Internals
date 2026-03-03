#include "tftp.h"

void handle_client(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, tftp_packet *packet);

int Mode;
int main() {
    system("clear");
    int sock_fd;
    struct sockaddr_in serv_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    tftp_packet packet;
    Mode = 512;

    // Create UDP socket
    if((sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("");
        return 0;
    }

    // Set socket timeout option
    //TODO Use setsockopt() to set timeout option

    
    // Set up server address
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = inet_addr(SERVER_IP);


    // Bind the socket
    bind(sock_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    char msg[50] = {0};
    int len;
    printf("TFTP Server listening on port %d...\n", PORT);

    recvfrom(sock_fd, msg, sizeof(msg), 0, (struct sockaddr *) &serv_addr, &len);
    
    printf("%s\n", msg);
    
    // recvfrom(sock_fd, msg, sizeof(msg), 0, (struct sockaddr *) &serv_addr, &len);
    // printf("File name %s\n", msg);
    // Main loop to handle incoming requests
    while (1) {
        int n = recvfrom(sock_fd, &packet, BUFFER_SIZE, 0, (struct sockaddr *)&client_addr, &client_len);
        if (n < 0) {
            perror("Receive failed or timeout occurred");
            continue;
        }
         handle_client(sock_fd, client_addr, client_len, &packet);
    }

    close(sock_fd);
    return 0;
}

void handle_client(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, tftp_packet *packet) 
{
    switch(packet->opcode)
    {
        case 0:
            close(sockfd);
            printf("Server is exiting\n");
            exit(0);
        case RRQ:
            printf("Calling send file for : %s\n", packet -> body.request.filename);
            send_file(sockfd, client_addr, client_len, packet -> body.request.filename);
            break;

        case WRQ:
            printf("calling recv file for : %s\n", packet -> body.request.filename);
            receive_file(sockfd, client_addr, client_len, packet -> body.request.filename);
            break;
        
        case 4:
            switch(packet -> body.request.mode)
            {
                case 1:
                Mode = 512;
                break;
            
                case 2:
                Mode = 1;
                break;

                case 3:
                Mode = 0;
                break;
            }
            break;
    }
    return;
    // Extract the TFTP operation (read or write) from the received packet
    // and call send_file or receive_file accordingly
}




