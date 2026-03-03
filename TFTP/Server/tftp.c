/* Common file for server & client */

#include "tftp.h"

extern int Mode;
void send_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename) 
{
    // Implement file sending logic here
    tftp_packet ack;
    ack.body.ack_packet.block_number = 0;
    int fd = open(filename, O_CREAT | O_EXCL | O_RDONLY, 0644);
    if(errno != EEXIST)
    {
        ack.body.ack_packet.block_number = -1;
        sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr *)&client_addr, sizeof(ack));
        remove(filename);
        printf("File is not present\n");
        return;
    }
    fd = open(filename, O_RDONLY, 0644);
    sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr *)&client_addr, sizeof(ack));

    int ret;
    tftp_packet d_packet;
    d_packet.body.data_packet.block_number = 0;
    do{
        memset(d_packet.body.data_packet.data, 0, sizeof(d_packet.body.data_packet.data));
        ret = read(fd, d_packet.body.data_packet.data, Mode);
        if(Mode == 0)
        {
            char buff[512];
            for(int i = 0; i < 512; i++)
            {
                ret = read(fd, &buff[i], 1);
                if(buff[i] == '\n')
                {
                    buff[i++] = '\r';
                    buff[i] = '\n';
                }
            }
            strcpy(d_packet.body.data_packet.data, buff);
        }
        sendto(sockfd, &d_packet, sizeof(d_packet), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));
        
        printf("Data send : %s\n", d_packet.body.data_packet.data);
        recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)&client_addr, &client_len);
        (d_packet.body.data_packet.block_number)++;
    }while((ret == Mode && Mode) || !Mode && ret == 1);
    printf("%d packet sended\n", d_packet.body.data_packet.block_number);

}

void receive_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename) 
{
    printf("Mode = %d\n", Mode);
    // Implement file receiving logic here
    int fd = open(filename, O_EXCL | O_CREAT | O_WRONLY, 0644);
    if(errno == EEXIST)
    {
	    fd = open(filename, O_WRONLY | O_TRUNC, 0644);
    }
    printf("%s file opened\n", filename);
    int ret;
    tftp_packet d_packet, ack;
    do{
        memset(d_packet.body.data_packet.data, 0, sizeof(d_packet.body.data_packet.data));
        recvfrom(sockfd, &d_packet, sizeof(d_packet), 0, (struct sockaddr *)&client_addr, &client_len);
        printf("Data recv : %s\n", d_packet.body.data_packet.data);
        ret = write(fd, d_packet.body.data_packet.data, strlen(d_packet.body.data_packet.data));
        
        ack.body.ack_packet.block_number = d_packet.body.data_packet.block_number;
        sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)&client_addr, sizeof(client_addr));
    }while(ret == Mode || Mode == 0 && ret == 512);
    printf("%d packs recieved\n", d_packet.body.data_packet.block_number);
}