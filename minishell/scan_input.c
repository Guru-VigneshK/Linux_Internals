#include "main.h"

extern char *external_commands[200];
extern char *internal_commands[4];
extern char cmd[50], user[20];
int status;
pid_t pid;
job_list *head;


void Insert_list()
{
    printf("\n[%d]+\tstopped\t%s\n", pid, cmd);
        job_list *new = malloc(sizeof(job_list));
        job_list *temp = head;

        new -> pid = pid;
        strcpy(new -> cmd, cmd);
        new -> next = NULL;
        if(head == NULL)
        {
            head = new;
            return;
        }
        while(temp -> next)
        {
            temp = temp -> next;
        }
        temp -> next = new;
}
int checkps1(char *input_string)
{
    char *temp = NULL;
    if((temp = strstr(input_string, "PS1=")))
    {
        if(temp != input_string)
        {
            printf(ANSI_COLOR_RED "Error: '%s' command not found\n" ANSI_COLOR_RESET, input_string);
            return ERROR;
        }
        for(int i = 0; input_string[i] != '\0';i++)
        {
            if(input_string[i] == ' ' || input_string[i] == '\t')
            {
                printf(ANSI_COLOR_RED "Error: Command not found\n"ANSI_COLOR_RESET);
                return ERROR;
            }
        }
        
        if(input_string[4] == '\0')
        {
            printf(ANSI_COLOR_RED "Error: Command not found\n"ANSI_COLOR_RESET);
            return ERROR;
        }
        return SUCCESS;
    }
    return FAILURE;
}

char *get_command(char *input_string)
{
    char *Cmd = malloc(30);
    int i = 0; 
    for(;input_string[i] != '\0' && input_string[i] != ' ';i++)
    {
        Cmd[i] = input_string[i];
    }
    Cmd[i]='\0';
    return Cmd;
}

int check_command_type(char *command)
{
    for(int i = 0; i < 7; i++)
    {
        if(strcmp(command, internal_commands[i]) == 0)
            return BUILTIN;
    }

    for(int i = 0; i < 154; i++)
    {
        if(strcmp(command, external_commands[i]) == 0)
            return EXTERNAL;
    }
    return NO_COMMAND;
}

void sigint_handler(int signum)
{
    if(cmd[0] == '\0')
        printf(ANSI_COLOR_GREEN ANSI_BOLD "\n%s"ANSI_COLOR_RESET":", user);
    fflush(stdout);
}

void sigtstp_handler(int signum)
{
    if(cmd[0])
    {
        Insert_list();
    }else
    {
        printf(ANSI_COLOR_GREEN ANSI_BOLD "\n%s"ANSI_COLOR_RESET": ", user);
        fflush(stdout);
    }
}

void scan_input()
{
    //Registering the ^c ^z signals
    signal(SIGINT, sigint_handler);
    signal(SIGTSTP, sigtstp_handler);

    //Taking reference of user_name and command
    while(1)
    {
        //Clearing output buffer and setting input string to 0
        fflush(stdout);
        memset(cmd,'\0',strlen(cmd));
    //Getting input from user by prompt and clearing input buffer
    printf(ANSI_COLOR_GREEN ANSI_BOLD "%s"ANSI_COLOR_RESET": ", user);
    scanf("%[^\n]", cmd);
    __fpurge(stdin);

    if(cmd[0] == '\0')
        continue;

    int ret = 0;
    //Checking the command is PS1=
    if((ret = checkps1(cmd)) == SUCCESS)
    {
        strcpy(user, cmd+4);
        continue;
    }
    else if (ret == ERROR)
        continue;
    
    /*Getting the command seperatly from the input
    i/p : ls -l
    o/p : ls*/
    char *Cmd = get_command(cmd);
    //printf("cmd is %s\n", cmd);
    //Check the command is external or internal command or invaid
    ret = check_command_type(Cmd);
    switch(ret)
    {
        case 1:
            //printf("Internal command\n");
            execute_internal_commands(cmd);
            break;
        case 2:
        {
            //Creating a child process to execute the external command
            pid = fork();
            if(pid == 0)
            {
                // signal(SIGINT, SIG_DFL);
                execute_external_commands(cmd);
                //printf("External command\n");
            }
            else if(pid > 0 )
            {
                //Parent process will wait until a signal occurs or process termination
                waitpid(pid,&status,WUNTRACED);
            }
            break;
        }
        case 3:
            printf("Command not found\n");
    }
    }
}
