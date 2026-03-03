#include <stdio.h>
#include <string.h>
#include "main.h"

char user[20] = {"Minishell$"};
char cmd[50] = {0};
char *external_commands[200];
char *internal_commands[7] = {"exit", "cd", "pwd", "echo", "jobs", "fg", "bg"};
int main()
{
    system("clear");
	
	extract_external_commands();
	
	scan_input();
}

void extract_external_commands()
{
    int fd = open("external_commands.txt", O_RDONLY), i = 0, j = 0;
    char command[20];
	char buff;
	while(read(fd, &buff, 1))
	{
		if( buff == '\n')
		{
			external_commands[i] = malloc(j+1);
			command[j] = '\0';
			strcpy(external_commands[i], command);
			j = 0;
			i++;
		}
		else
			command[j++] = buff;
    }
}
