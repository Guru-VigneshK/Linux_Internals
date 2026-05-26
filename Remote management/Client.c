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
#include <stdio_ext.h>
#include <string.h>
#include <stdlib.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/stat.h>

typedef struct
{
	char cmd[20];
	char arg[20];
} Command;

#define SERVER_IP_ADDRESS "127.0.0.1"
#define SERVER_PORT 5000
#define CLIENT_BUFF_SIZE 20

int main()
{
	int sock_fd, c_size, index = 0;
	char input[CLIENT_BUFF_SIZE];
	struct sockaddr_in serv_addr;
	char *history[50], *resp = malloc(256);

	/* Create a client socket */
	if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
	{
		printf("Error: Could not create socket\n");
		return 1;
	}

	/* Binding with client socket is optional here */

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
		printf("Connection successful\n");

	printf("INFO: Connected to server\nType help to get the list of commands\n");
	int fd = open(".remote_history", O_CREAT | O_RDONLY, 0644);
	int i, ret;
	for (i = 0; i < 50; i++)
	{
		history[i] = malloc(256);
		ret = read(fd, history[i], 256);
		if (ret <= 0)
			break;
	}
	close(fd);
	index = i;
	while (1)
	{
		printf("Client]>");
		scanf("%[^\n]", input);

		__fpurge(stdin);

		history[index++] = strdup(input);

		if (strcmp(input, "help") == 0)
		{
			printf("Available commands:\n");
			printf("get-mem <process-name> - For fetching the memory usage of given process\n");
			printf("get-cpu-usage <process-name> - For fetching CPU usage of the given process\n");
			printf("get-ports-used <process-name> - For fetching the socket ports used by given process\n");
			printf("get-open-fd <process-name> - For fetching the open file descriptors of a given process\n");
			printf("kill <process-name> - For killing a given process\n");
			printf("history - Show command history\n");
			printf("help - Shows this help message\n");
			continue;
		}
		else if (strcmp(input, "history") == 0)
		{
			// termios, non-chronical mode
			struct termios orig_termios;

			tcgetattr(STDIN_FILENO, &orig_termios);
			struct termios new_termios = orig_termios;
			new_termios.c_lflag &= ~(ICANON | ECHO);
			tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);
			char ch;
			printf("Client]>%s", history[index - 1]);
			while (1)
			{

				ch = getchar();
				if (ch == '\n')
				{
					tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
					break;
				}
				else if (ch == 'A')
				{ // Up arrow
					if (index > 0)
						printf("\rClient]>%s", history[--index]);
				}
				else if (ch == 'B')
				{ // Down arrow
					if (index < sizeof(history) / sizeof(history[0]) - 1)
						printf("\rClient]>%s", history[++index]);
				}
			}
			continue;
		}

		Command Cmd;
		sscanf(input, "%s %s", Cmd.cmd, Cmd.arg);

		/* Send the message to server */
		c_size = send(sock_fd, (void *)&Cmd, sizeof(Cmd), 0);

		if (c_size > 0)
			printf("INFO: Message sent to server successsfully\n");
		else
			printf("Error: Message send\n");

		recv(sock_fd, resp, 256, 0);
		printf("Response from server: %s\n", resp);
	}
	fd = open(".remote_history", O_WRONLY | O_APPEND);
	for (int i = 0; i < index; i++)
	{
		write(fd, history[i], strlen(history[i]));
		write(fd, "\n", 1);
	}
	close(sock_fd);
	close(fd);
}