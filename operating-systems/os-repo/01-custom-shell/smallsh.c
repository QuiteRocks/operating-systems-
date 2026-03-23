// This program is made by Zahra Alsulaimawi
// The program does the following...
// Provide a prompt for running commands
// Handle blank lines and comments, which are lines beginning with the # character
// Provide expansion for the variable $$ ( process ID)
// Execute 3 commands exit, cd, and status via code built into the shell
// Execute other commands by creating new processes using a function from the exec family of functions
// Support input and output redirection
// Support running commands in foreground and background processes
// Implement custom handlers for 2 signals, SIGINT and SIGTSTP
// Credits: w3schools, geeksforgeeks.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>

#define maxCommandLength 2048
#define maxArguments 512

int foregroundOnly = 0;
int lastStatus = 0;

void handle_SIGTSTP(int signo) { //handler for SIGTSTP 
    if (foregroundOnly) {
        write(STDOUT_FILENO, "\nExiting foreground-only mode\n", 29);
        foregroundOnly = 0; //flag to allow backgroudn proccess
    } else {
        write(STDOUT_FILENO, "\nEntering foreground-only mode (& is now ignored)\n", 51);
        foregroundOnly = 1; //deny the force to background proccess
    }
}

void expand_pid(char* str) { //if user type in command $$, then this funcation will replace the $$ with ID proccess
    char pidStr[10];
    snprintf(pidStr, 10, "%d", getpid());
    char buffer[maxCommandLength];
    char* pos;
    while ((pos = strstr(str, "$$")) != NULL) { // find if there is $$ in the string
        strncpy(buffer, str, pos - str);
        buffer[pos - str] = '\0';
        strcat(buffer, pidStr); // add the proccess ID
        strcat(buffer, pos + 2); //add the rest of the string after $$
        strcpy(str, buffer); //copy the mofined string
    }
}

int handle_builtin(char** args, int* shouldExit) { //excueates bulitin command
    if (strcmp(args[0], "exit") == 0) { //handle the exit command
        *shouldExit = 1; 
        return 1;
    } else if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) chdir(getenv("HOME")); //change to home idrcly if no arugemnt is given
        else if (chdir(args[1]) == -1) perror("cd");
        return 1;
    } else if (strcmp(args[0], "status") == 0) {
        if (WIFEXITED(lastStatus)) printf("exit value %d\n", WEXITSTATUS(lastStatus)); //print exit value last command
        else printf("terminated by signal %d\n", WTERMSIG(lastStatus));
        return 1;
    }
    return 0;
}

void execute_command(char** args, int background, char* inputFile, char* outputFile) { // Fork and execute not builtin commands
    pid_t pid = fork(); //creat new process
    if (pid == -1) {
        perror("fork failed");
        exit(1);
    } else if (pid == 0) { //child process
        if (inputFile) { //handle redircation, if input redirction if specfied
            int inFd = open(inputFile, O_RDONLY);
            if (inFd == -1) { perror("cannot open input file"); exit(1); }
            dup2(inFd, 0); //redircet standard input to the file
            close(inFd);
        }
        if (outputFile) {
            int outFd = open(outputFile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (outFd == -1) { perror("cannot open output file"); exit(1); }
            dup2(outFd, 1);
            close(outFd);
        }
        if (background && !inputFile) { //if runing in background wihtout input file speicfied
            int devNull = open("/dev/null", O_RDONLY);
            dup2(devNull, 0); close(devNull);
        }
        if (background && !outputFile) { //if runing in background wihtout output file speicfied
            int devNull = open("/dev/null", O_WRONLY);
            dup2(devNull, 1); close(devNull);
        }

        execvp(args[0], args);// Execute command
        perror("execvp failed"); // Only runs if execvp fails
        exit(1);
    } else {
        if (background && !foregroundOnly) {
            printf("background pid is %d\n", pid);
            fflush(stdout);
        } else {
            waitpid(pid, &lastStatus, 0);
            if (WIFSIGNALED(lastStatus)) printf("terminated by signal %d\n", WTERMSIG(lastStatus));
        }
    }
}

int main() { //setting up SIGSTP
    struct sigaction SIGTSTP_action = {0};
    SIGTSTP_action.sa_handler = handle_SIGTSTP;
    sigaction(SIGTSTP, &SIGTSTP_action, NULL);

    char* line = NULL;
    size_t len = 0; //length of input line buffeer
    int shouldExit = 0;

    while (!shouldExit) { //loops until you run exit comand
        printf(": "); //print the prompt
        fflush(stdout); // forcfully send the output buffer
        
        if (getline(&line, &len, stdin) == -1) {
            clearerr(stdin);
            continue;
        }

        if (line[0] == '#' || line[0] == '\n') continue; // Ignore comments and blank lines

        expand_pid(line); // Expand $$ to process ID

        char* args[maxArguments]; //array to store command arugments
        char* inputFile = NULL;
        char* outputFile = NULL;
        int background = 0;

        char* token = strtok(line, " \n");
        int i = 0; //arugemnt index
        while (token) {
            if (strcmp(token, "<") == 0) inputFile = strtok(NULL, " \n"); //handle input redirction
            else if (strcmp(token, ">") == 0) outputFile = strtok(NULL, " \n");
            else if (strcmp(token, "&") == 0 && !strtok(NULL, " \n")) background = 1;
            else args[i++] = token; //stores arugment
            token = strtok(NULL, " \n"); //gets the next token
        }
        args[i] = NULL; //argument array

        if (args[0] == NULL) continue; //if no cammand is inputed then goes to the next one

        if (!handle_builtin(args, &shouldExit)) { //if command is not bulitin
            if (foregroundOnly) background = 0; //in forground only force the command to run foreground
            execute_command(args, background, inputFile, outputFile);
        }

        int bgStatus; //check for finshed background processe
        pid_t bgPid; 
        while ((bgPid = waitpid(-1, &bgStatus, WNOHANG)) > 0) {
            if (WIFEXITED(bgStatus)) printf("background pid %d is done: exit value %d\n", bgPid, WEXITSTATUS(bgStatus)); //check if proccese are done
            else if (WIFSIGNALED(bgStatus)) printf("background pid %d is done: terminated by signal %d\n", bgPid, WTERMSIG(bgStatus)); 
        }
    }

    free(line);
    return 0; //exit program
}
