#include "main.h"

extern pid_t pid;
extern int status;

int n_pipe_function(char *args[], int p_count, int index[p_count])
{
    int back_in = dup2(0, 10);
    int back_out = dup2(1, 11);
    
    for(int i = 0; i <= p_count;i++)
    {
        int fd[2];
        if(i != p_count)
        {
            if(pipe(fd) < 0)
            {
            perror("Error : pipe\n");
            exit(0);
            }
        }

	    pid = fork();

        if(pid > 0)
        {
            //parent
            if(i != p_count)
            {
                close(fd[1]);
                dup2(fd[0], 0);
            }
        }
        else if(pid == 0)
        {
            //Child
            close(fd[0]);
            if(i != p_count)
            {
                dup2(fd[1], 1);
            }
            //printf("%s, %s\n",args[index[i]], *(args + index[i]));
            execvp(args[index[i]], args + index[i]);
            perror("Error : Execvp\n");
            exit(0);
        }
        else
        {
            perror("Error : Fork\n");
            exit(0);
        }
    }
    for(int i = 0; i<= p_count; i++)
        wait(NULL);
    dup2(back_in, 0);
    dup2(back_out, 1);
    return 0;
}

void execute_external_commands(char *input_string)
{
    int i = 0, argc, p_count = 0;
    char *args[10] = {0}, command[20];
    strcpy(command, input_string);
    char *token = strtok(command, " ");
    while (token != NULL && i < 10)
    {
        args[i++] = token;
        token = strtok(NULL, " ");
    }
    args[i] = NULL;
    argc = i;
    int index[argc];
    index[p_count] = 0;
    // check pipe count 
    for(int i = 1; i < argc; i++)
    {
        if(strcmp(args[i], "|") == 0)
        {
            args[i] = NULL;
            p_count++;
            index[p_count] = i + 1;
        }
    }

    // pipe count is = 0
    if(p_count == 0)
    {
        execvp(args[0], args);
        perror("");
        printf("Error : execlp\n");
    }
    //pipe count > 0 
    else
    {
        // call n_pipe_function
        printf("Calling n_pipe\n");
        n_pipe_function(args, p_count, index);
    }
}
