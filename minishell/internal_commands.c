#include "main.h"

extern int status;
extern pid_t pid;
extern job_list *head;

void sigchld_handler(int signum)
{
    //Wait for any one of the process to terminate
    waitpid(-1, NULL, WNOHANG);
    //printf("[%d]+\tDone %s\n",temp -> pid, temp -> cmd);
    fflush(stdout);
    //signal(SIGCHLD, SIG_DFL);
}

void execute_internal_commands(char *input_string)
{
    if(strcmp(input_string, "exit") == 0)
    {
        printf("exit\n");
        exit(0);
    }
    if(strcmp(input_string, "pwd") == 0)
        printf("%s\n",getcwd(NULL,0));
    
    else if(strstr(input_string, "cd"))
    {

        if(chdir(input_string+3) == 0)
            printf("directory changed\n");
        else
            printf("Directory not found\n");
    }
    else if(strstr(input_string, "echo"))
    {
        if(input_string[6])
        if(strcmp(input_string+5, "$$") == 0)
            printf("Pid of shell %d\n", getpid());
        else if(strcmp(input_string+5, "$?") == 0)
            printf("%d exit status %d\n", pid, WEXITSTATUS(status));
        else if(strcmp(input_string+5, "$SHELL") == 0)
            printf("%s\n", getenv("SHELL"));
        else
            printf("%s\n", input_string+5);
    }
    else if(strcmp(input_string, "jobs") == 0)
    {
        job_list *temp = head;
        while(temp)
        {
            printf("[%d]", temp -> pid);
            
            if(temp -> next == NULL)
                printf("+");
            else if(temp -> next -> next == NULL)
                printf("-");
            
                printf("\t\t%s\n", temp -> cmd);
            temp = temp -> next;
        }
    }
    else if(strcmp(input_string, "fg") == 0)
    {
        if(head == NULL)
        {
            printf("Currently no job\n");
            return;
        }
        //Traversing to the last job stopped
        job_list *temp = head, *prev = NULL;
        while(temp -> next)
        {
            prev = temp;
            temp = temp -> next;
        }
        printf("%s\n", temp -> cmd);
        //Continue the last stopped process by kill function and wait until termination 
        kill(temp -> pid, SIGCONT);
        waitpid(temp -> pid, NULL, 0);
        free(temp);
        if(prev)
            prev -> next = NULL;
        else
            head = NULL;
    }
    else if(strcmp(input_string, "bg") == 0)
    {
        if(head == NULL)
        {
            printf("Currently no jobs\n");
            return;
        }
        //Traversing to the last job stopped
        
        job_list *prev = NULL, *temp = head;
        while(temp -> next)
        {
            prev = temp;
            temp = temp -> next;
        }

        printf("[%d]+\t\t%s &\n",temp -> pid, temp -> cmd);
        //Continue the last stopped process by kill function and Registering signal handler to not be waited 
        kill(temp->pid, SIGCONT);
        signal(SIGCHLD, sigchld_handler);

        if(prev)
            prev -> next = NULL;
        else
            head = NULL;

        free(temp);
    }
}