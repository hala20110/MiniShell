
/*
 * 
 *
 * Template file.
 * You will need to add more code here to execute the command table.
 *
 * NOTE: You are responsible for fixing any bugs this code may have!
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <glob.h>
#include <wordexp.h>
#include <vector>
#include <string>
#include <cctype>
#include <iostream>
#include <sstream>
#include "command.h"
#include "tokenizer.h"
#include <errno.h>



static void glob_insert(SimpleCommand *sc, const std::string &word) { // wildcard check
    if (word.find('*') == std::string::npos && word.find('?') == std::string::npos) {
        sc->insertArgument(strdup(word.c_str()));
        return;
    }
    glob_t g;
    memset(&g, 0, sizeof(g));
    if (glob(word.c_str(), GLOB_NOCHECK, NULL, &g) == 0) {
        for (size_t i = 0; i < g.gl_pathc; ++i) {
            sc->insertArgument(strdup(g.gl_pathv[i]));
        }
    } else {
        sc->insertArgument(strdup(word.c_str())); // insert pattern as it is
    }
    globfree(&g);
}


static const char *CHILD_LOG = "log.txt"; //for handling children log 
static void append_child_log(pid_t pid, int status) {
    FILE *f = fopen(CHILD_LOG, "a");
    if (!f) return;
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    char timestr[64];
    strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M:%S", &tm);

    if (WIFEXITED(status)) {// if child exited normally
        fprintf(f, "%s child %d exited %d\n", timestr, pid, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {//if killed
        fprintf(f, "%s child %d signaled %d\n", timestr, pid, WTERMSIG(status));
    } else {
        fprintf(f, "%s child %d status %d\n", timestr, pid, status);
    }
    fclose(f);
}

static void sigchld_handler(int) { //for background child process
    int saved = errno;
    while (true) {
        int status = 0;
        pid_t pid = waitpid(-1, &status, WNOHANG);//Wait for any child without blocking 
        if (pid <= 0) break;
        append_child_log(pid, status);
    }
    errno = saved;
}

void parse(std::vector<Token> &tokens)
{
    Command &cmd = Command::_currentCommand; //uses global instance
    cmd.clear();
    SimpleCommand *currentSimpleCommand=new SimpleCommand();
    for(size_t i=0;i<tokens.size(); ++i)
    {
        Token t= tokens[i];
        if(t.type==TOKEN_EOF){
            break;
        }
        //handels pipeline |
        if(t.type==TOKEN_PIPE){
            if(currentSimpleCommand->_numberOfArguments>0) //checks if there is a command before |
            {
                cmd.insertSimpleCommand(currentSimpleCommand);
                currentSimpleCommand=new SimpleCommand(); // resets for comman after |
            }
            else{
                fprintf(stderr,"error empty command before pipe '|'\n");
            }
            continue;
        }
        //handles background &
        if(t.type == TOKEN_BACKGROUND)
        {
            cmd._background = 1; // sets flag to 1
            break;
        }
        //handles output redirect >
        if(t.type==TOKEN_REDIRECT){
            if(i + 1 >= tokens.size() || tokens[i+1].type==TOKEN_EOF){
                fprintf(stderr,"error missing filename after '>'\n");
                break;
            }
            ++i;
            Token filetok=tokens[i];
            if (cmd._outFile) free(cmd._outFile);
            cmd._outFile=strdup(filetok.value.c_str()); // strdup creates a copy of the filename string  and allocates to a new memory and returns pointer to it
            cmd._append=0;
            continue;
        }
        //handles output append >>
        if(t.type==TOKEN_APPEND){
            if(i+1>=tokens.size() || tokens[i+1].type==TOKEN_EOF){
                fprintf(stderr,"error missing filename after '>>'\n");
                break;

            }
            ++i;
            Token filetok=tokens[i];
            if (cmd._outFile) free(cmd._outFile);
            cmd._outFile=strdup(filetok.value.c_str());
            cmd._append=1;
            continue;
        }
        //handles input redirect <
        if (t.type == TOKEN_INPUT)
        {
            if (i + 1 >= tokens.size() || tokens[i + 1].type == TOKEN_EOF)
            {
                fprintf(stderr, "error missing filename after '<'\n");
                break;
            }
            ++i;
            Token filetok = tokens[i];
            if (cmd._inputFile) free(cmd._inputFile);
            cmd._inputFile = strdup(filetok.value.c_str());
            continue;
        }
        //handles error redirect 2>
        if (t.type == TOKEN_ERROR)
        {
            if (i + 1 >= tokens.size() || tokens[i + 1].type == TOKEN_EOF)
            {
                fprintf(stderr, "error missing filename after '2>'\n");
                break;
            }
            ++i;
            Token filetok = tokens[i];
            if (cmd._errFile) free(cmd._errFile);
            cmd._errFile = strdup(filetok.value.c_str());
            cmd._out_error = 0;
            continue;
        }
        if (t.type == TOKEN_REDIRECT_AND_ERROR)
        {
            if (i + 1 >= tokens.size() || tokens[i + 1].type == TOKEN_EOF)
            {
                fprintf(stderr, "error: missing filename after '>>&'\n");
                break;
            }
            ++i;
            Token filetok = tokens[i];
            if (cmd._errFile) free(cmd._errFile);
            if (cmd._outFile) free(cmd._outFile);
            cmd._errFile = strdup(filetok.value.c_str());
            cmd._outFile = strdup(filetok.value.c_str());
            cmd._out_error = 1;
            cmd._append = 1; 
            continue;
        }
        if (t.type == TOKEN_COMMAND) {
            currentSimpleCommand->insertArgument(strdup(t.value.c_str()));
            continue;
        }

        if (t.type == TOKEN_ARGUMENT)
        {
            glob_insert(currentSimpleCommand, t.value);
            continue;
        }

            fprintf(stderr, "error unexpected token type: %s\n", t.value.c_str());

    }
        if (currentSimpleCommand->_numberOfArguments > 0)
        {
            cmd.insertSimpleCommand(currentSimpleCommand);
        }
        else
        {
            free(currentSimpleCommand->_arguments);
            free(currentSimpleCommand);
        }

        cmd.execute();

}

SimpleCommand::SimpleCommand()
{
    _numberOfAvailableArguments = 5;
    _numberOfArguments = 0;
    _arguments = (char **)malloc(_numberOfAvailableArguments * sizeof(char *));
}

void SimpleCommand::insertArgument(char *argument)
{
    if (_numberOfAvailableArguments == _numberOfArguments + 1)
    {
        _numberOfAvailableArguments *= 2;
        _arguments = (char **)realloc(_arguments,
                                      _numberOfAvailableArguments * sizeof(char *));
    }

    _arguments[_numberOfArguments] = argument;
    _arguments[_numberOfArguments + 1] = NULL;

    _numberOfArguments++;
}

Command::Command()
{
    _numberOfAvailableSimpleCommands = 1;
    _simpleCommands = (SimpleCommand **)
        malloc(_numberOfAvailableSimpleCommands * sizeof(SimpleCommand *));

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _out_error= 0; 
    _background = 0;
    _append = 0; 
}

void Command::insertSimpleCommand(SimpleCommand *simpleCommand)
{
    if (_numberOfAvailableSimpleCommands == _numberOfSimpleCommands)
    {
        _numberOfAvailableSimpleCommands *= 2;
        _simpleCommands = (SimpleCommand **)realloc(_simpleCommands,
                                                    _numberOfAvailableSimpleCommands * sizeof(SimpleCommand *));
    }

    _simpleCommands[_numberOfSimpleCommands] = simpleCommand;
    _numberOfSimpleCommands++;
}

void Command::clear()
{
    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++)
        {
            free(_simpleCommands[i]->_arguments[j]);
        }

        free(_simpleCommands[i]->_arguments);
        free(_simpleCommands[i]);
    }

    if (_outFile)
    {
        free(_outFile);
    }

    if (_inputFile)
    {
        free(_inputFile);
    }

    if (_errFile)
    {
        free(_errFile);
    }

    _numberOfSimpleCommands = 0;
    _outFile = 0;
    _inputFile = 0;
    _errFile = 0;
    _background = 0;
    _append = 0;
    _out_error = 0;
}

void Command::print()
{
    printf("\n\n");
    printf("              COMMAND TABLE                \n");
    printf("\n");
    printf("  #   Simple Commands\n");
    printf("  --- ----------------------------------------------------------\n");

    for (int i = 0; i < _numberOfSimpleCommands; i++)
    {
        printf("  %-3d ", i);
        for (int j = 0; j < _simpleCommands[i]->_numberOfArguments; j++)
        {
            printf("\"%s\" \t", _simpleCommands[i]->_arguments[j]);
        }
    }

    printf("\n\n");
    printf("  Output       Input        Error        Err&Out       Background\n");
    printf("  ------------ ------------ ------------ ------------ ------------\n");
    printf("  %-12s %-12s %-12s %-12s %-12s\n", _outFile ? _outFile : "default",
           _inputFile ? _inputFile : "default", _errFile ? _errFile : "default", _out_error == 1 ? _errFile : "default"
           ,_background ? "YES" : "NO");
    printf("\n\n");
}

void Command::execute()
{
    print();
    if (_numberOfSimpleCommands == 0) { // checks for empty commands
        clear();
        return;
    }
    if (_numberOfSimpleCommands == 1) {
        SimpleCommand *sc = _simpleCommands[0];
        if (sc->_numberOfArguments > 0) {
            const char *cmd0 = sc->_arguments[0];
            if (strcmp(cmd0, "exit") == 0) {
                clear();
                exit(0);
            }
            if (strcmp(cmd0, "cd") == 0) {
                const char *dir = NULL;
                if (sc->_numberOfArguments >= 2) dir = sc->_arguments[1];
                if (!dir) {
                    dir = getenv("HOME"); // go to home
                    if (!dir) dir = "/"; // go to root
                }
                printf("Changing to directory '%s'\n", dir);
                if (chdir(dir) != 0) {
                    perror("cd");
                }
                else {
                    char cwd[4096];
                    if (getcwd(cwd, sizeof(cwd)) != NULL) { //get current working directory
                        printf("You are now in %s\n", cwd);
                    } else {
                        perror("getcwd");
                    }
                }
                clear();
                return;
            }
        }
    }
    int n = _numberOfSimpleCommands;
    std::vector<int> pipefds;
    if (n > 1) {
        //multiple commands need pipe
        pipefds.resize((n - 1) * 2);
    } else {
            //only one command no pipes needed
            pipefds.resize(0);
    }

    for (int i = 0; i < n - 1; ++i) { //creates pipes
        if (pipe(&pipefds[i * 2]) == -1) {
            perror("pipe");
            clear();
            return;
        }
    }

    std::vector<pid_t> pids; //list to track children
    pids.reserve(n);//make space for n process ids
    for (int i = 0; i < n; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
           
            for (int fd : pipefds) if (fd) close(fd);//close all pipes
            clear();
            return;
        }

        if (pid == 0) {
            if (i > 0) {
                int read_fd = pipefds[(i - 1) * 2];//read input from prev command
                if (dup2(read_fd, STDIN_FILENO) == -1) {
                    perror("dup2 stdin");
                    exit(1);
                }
            } else {
                if (_inputFile) {
                    int infd = open(_inputFile, O_RDONLY);
                    if (infd < 0) {
                        fprintf(stderr, "open input '%s' failed: %s\n", _inputFile, strerror(errno));
                        exit(1);
                    }
                    if (dup2(infd, STDIN_FILENO) == -1) {
                        perror("dup2 input");
                        exit(1);
                    }
                    close(infd);
                }
            }

            if (i < n - 1) { // if it is not the last command
                int write_fd = pipefds[i * 2 + 1];
                if (dup2(write_fd, STDOUT_FILENO) == -1) {
                    perror("dup2 stdout");
                    exit(1);
                }
            } else { // if last command
                if (_outFile) {
                    int flags = O_WRONLY | O_CREAT | (_append ? O_APPEND : O_TRUNC);
                    int outfd = open(_outFile, flags, 0644);
                    if (outfd < 0) {
                        fprintf(stderr, "open output '%s' failed: %s\n", _outFile, strerror(errno));
                        exit(1);
                    }
                    if (dup2(outfd, STDOUT_FILENO) == -1) {
                        perror("dup2 output");
                        exit(1);
                    }
                    close(outfd);

                    if (_out_error == 1) { // >>&
                        if (dup2(STDOUT_FILENO, STDERR_FILENO) == -1) {
                            perror("dup2 out->err");
                            exit(1);
                        }
                    }
                }
            }
            if (_errFile && _out_error == 0) { //if 2>
                int errfd = open(_errFile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (errfd < 0) {
                    fprintf(stderr, "open err '%s' failed: %s\n", _errFile, strerror(errno));
                    exit(1);
                }
                if (dup2(errfd, STDERR_FILENO) == -1) {
                    perror("dup2 err");
                    exit(1);
                }
                close(errfd);
            }

            for (int fd : pipefds) { //close all pipe files in child
                if (fd > 0) close(fd);
            }

            char **args = _simpleCommands[i]->_arguments;
            if (args == NULL || args[0] == NULL) {
                exit(0);
            }
            execvp(args[0], args);
            fprintf(stderr, "execvp failed for '%s': %s\n", args[0], strerror(errno));
            exit(1);
        } else {
            pids.push_back(pid);//in parent:add the childs id to the pids list
        }
    }
    for (int fd : pipefds) { //close pipes in parent
        if (fd > 0) close(fd);
    }

    if (_background) {
        if (!pids.empty()) {
            printf("[background] pid %d\n", pids.back()); 
        }
        clear();
        return;//Return immediately to shell prompt and dont wait for the comman to finish bec it is a bckgrnd process
    }
    for (pid_t child_pid : pids) { // loop through child id list
        int status = 0;
        while (true) {
            pid_t w = waitpid(child_pid, &status, 0);//wait for child to finish
            if (w == -1) {
                if (errno == EINTR) {
                    continue; 
                } else if (errno == ECHILD) {
                    break;
                } else {
                    perror("waitpid");
                    break;
                }
            } else {
                append_child_log(child_pid, status);
                break;
            }
        }
    }

    clear();
}

void Command::prompt()
{
    printf("myshell>");
    fflush(stdout);
    std::string input;
    while (true)
    {
        if (!std::getline(std::cin, input)) { //if ctrl-d exit loop
            printf("\n");
            break;
        }
        std::vector<Token> tokens = tokenize(input);
        parse(tokens);
        printf("myshell>");
        fflush(stdout);
    }
}

Command Command::_currentCommand; //global instance
SimpleCommand *Command::_currentSimpleCommand;

int main()
{
    signal(SIGCHLD, sigchld_handler);//handle finished children
    signal(SIGINT, SIG_IGN);//ignore ctrl-c

    Command::_currentCommand.prompt();
    return 0;
}
