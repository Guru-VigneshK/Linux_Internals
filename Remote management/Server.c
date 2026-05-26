#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <dirent.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>

typedef struct
{
	char cmd[20];
	char arg[20];
} Command;

/* Change SERVER_IP to appropriate values */
#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 5000
#define SERVER_LENGTH 10
#define SERVER_BUFF 20

int find_pid(char *process_name)
{
	struct dirent **namelist;
	int n = scandir("/proc", &namelist, NULL, alphasort);

	// Find numeric directories in /proc
	while (n--)
	{
		if (isdigit(namelist[n]->d_name[0]))
		{
			// Read /proc/<pid>/comm and check if it matches process_name
			char comm_path[300];
			sprintf(comm_path, "/proc/%s/comm", namelist[n]->d_name);
			int fd = open(comm_path, O_RDONLY);
			char comm[20];
			read(fd, comm, sizeof(comm));
			close(fd);
			sscanf(comm, "%s", comm); // Remove newline character
			// printf("Checking process %s. with PID %s.\n", comm, process_name);
			if (strcmp(comm, process_name) == 0)
			{
				// printf("Found process %s with PID %s\n", process_name, namelist[n]->d_name);
				return atoi(namelist[n]->d_name);
			}
		}
		free(namelist[n]);
	}
	// For each numeric directory, read /proc/<pid>/comm and check if it matches process_name

	return -1;
}

char *get_memory_usage(char *process_name)
{
	// printf("Finding PID for process: %s\n", process_name);
	int pid = find_pid(process_name);
	if (pid == -1)
	{
		printf("Process %s not found\n", process_name);
		return NULL;
	}
	char status_path[300];
	sprintf(status_path, "/proc/%d/status", pid);
	FILE *fp = fopen(status_path, "r");
	char line[256];
	while (fgets(line, sizeof(line), fp))
	{
		if (strncmp(line, "VmRSS:", 6) == 0)
		{
			char *resp = malloc(strlen(line) + 1);
			strcpy(resp, line);
			printf("Memory usage of process %s (PID %d): %s", process_name, pid, line + 6);
			fclose(fp);
			return resp;
		}
	}
	fclose(fp);
	return NULL;
}

char *get_cpu_usage(char *process_name)
{
	int pid = find_pid(process_name);
	if (pid == -1)
	{
		printf("Process %s not found\n", process_name);
		return NULL;
	}
	char stat_path[300];
	sprintf(stat_path, "/proc/%d/stat", pid);
	FILE *fp = fopen(stat_path, "r");
	char buffer[1024];
	fgets(buffer, sizeof(buffer), fp);
	fclose(fp);

	char comm[20], state;
	unsigned long utime, stime;
	sscanf(buffer, "%*d %s %c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu", comm, &state, &utime, &stime);

	double total_time = (double)(utime + stime) / sysconf(_SC_CLK_TCK);
	char *resp = malloc(50);
	sprintf(resp, "CPU usage of process %s (PID %d): %.2f seconds\n", process_name, pid, total_time);
	return resp;
}

char *get_ports_used(char *process_name)
{
	int pid = find_pid(process_name);
	if (pid == -1)
	{
		printf("Process %s not found\n", process_name);
		return NULL;
	}
	char fd_path[300];
	sprintf(fd_path, "/proc/%d/fd", pid);
	DIR *dir = opendir(fd_path);
	struct dirent *entry;
	char *resp = malloc(300);
	sprintf(resp, "Ports used by process %s (PID %d):\n", process_name, pid);
	while ((entry = readdir(dir)) != NULL)
	{
		if (entry->d_type == DT_LNK)
		{
			char link_path[300];
			sprintf(link_path, "%s/%s", fd_path, entry->d_name);
			char target[300];
			readlink(link_path, target, sizeof(target));
			if (strstr(target, "socket:") != NULL)
			{
				strcat(resp, target);
				strcat(resp, "\n");
			}
		}
	}

	closedir(dir);
	return resp;
}

char *get_open_fd(char *process_name)
{
	int pid = find_pid(process_name);
	if (pid == -1)
	{
		printf("Process %s not found\n", process_name);
		return NULL;
	}
	char fd_path[300];
	sprintf(fd_path, "/proc/%d/fd", pid);
	DIR *dir = opendir(fd_path);
	struct dirent *entry;
	char *resp = malloc(300);
	sprintf(resp, "Open file descriptors of process %s (PID %d):\n", process_name, pid);
	while ((entry = readdir(dir)) != NULL)
	{
		if (entry->d_type == DT_LNK)
		{
			char link_path[300];
			sprintf(link_path, "%s/%s", fd_path, entry->d_name);
			char target[300];
			readlink(link_path, target, sizeof(target));
			strcat(resp, target);
			strcat(resp, "\n");
		}
	}
	closedir(dir);
	return resp;
}

void handle_client(int data_sock_fd)
{
	Command Cmd;
	printf("New child forked...awaiting for input from client\n");
	char *resp;
	while (1)
	{
		/* Try to get some actual data from client */
		recv(data_sock_fd, (void *)&Cmd, sizeof(Cmd), 0);

		/* Print the data received from client */
		printf("Here is the client data: %s process name: %s\n", Cmd.cmd, Cmd.arg);

		if (strcmp(Cmd.cmd, "get-mem") == 0)
		{
			// printf("Calling get mem fun\n");
			resp = get_memory_usage(Cmd.arg);
		}
		else if (strcmp(Cmd.cmd, "get-cpu-usage") == 0)
		{
			// printf("Calling get cpu usage fun\n");
			resp = get_cpu_usage(Cmd.arg);
		}
		else if (strcmp(Cmd.cmd, "get-ports-used") == 0)
		{
			// printf("Calling get ports used fun\n");
			resp = get_ports_used(Cmd.arg);
		}
		else if (strcmp(Cmd.cmd, "get-open-fd") == 0)
		{
			// printf("Calling get open fd fun\n");
			resp = get_open_fd(Cmd.arg);
		}
		else if (strcmp(Cmd.cmd, "kill") == 0)
		{
			// printf("Calling kill process fun\n");
			int pid = find_pid(Cmd.arg);
			if (pid == -1)
			{
				printf("Process %s not found\n", Cmd.arg);
				return;
			}
			kill(pid, SIGKILL);
			resp = malloc(100);
			sprintf(resp, "Process %s (PID %d) killed successfully\n", Cmd.arg, pid);
		}
		else
		{
			resp = "Invalid command received from client\n";
			// printf("Invalid command received from client\n");
		}
		/* Send the message to client */
		send(data_sock_fd, (void *)resp, strlen(resp) + 1, 0);
	}
	/* Close the data socket now */
	close(data_sock_fd);
}

int main()
{
	int sock_fd, data_sock_fd, pid;
	struct sockaddr_in serv_addr;
	// Command Cmd;

	printf("TCP_SERVER: Concurrent server is waiting...\n");

	/* Create a TCP socket */
	/* This first socket is control connection, all clients connect here */
	sock_fd = socket(AF_INET, SOCK_STREAM, 0);

	/* Bind it to a particular IP address & port) */
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
	serv_addr.sin_port = htons(SERVER_PORT);

	bind(sock_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr));

	/* Wait and listen for incoming connections */
	listen(sock_fd, SERVER_LENGTH);

	/* Get into infinite loop as this is a server */
	while (1)
	{
		data_sock_fd = accept(sock_fd, (struct sockaddr *)NULL, NULL);

		pthread_t client_id;
		pthread_create(&client_id, NULL, (void *)handle_client, (void *)data_sock_fd);
	}

	/* It doesn't get here, incase it gets close the control socket */
	close(sock_fd);
}
