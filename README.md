# MINI SHELL

A shell written in C++ that demonstrates core operating system concepts including process management, pipes, I/O redirection, and signal handling.

## Folder Structure

    ├── Makefile          
    ├── command.h         
    ├── command.cc        
    ├── tokenizer.h       
    ├── tokenizer.cc   
    ├── README.md
    ├── myshell
    └── log.txt           

## Functionality

- Command Execution : Execute external programs with arguments

- Pipeline Support : Connect multiple commands 

- I/O Redirection : Comprehensive input/output redirection

- Background Processes : Run commands in background with &

- Built-in Commands : Essential shell commands implemented natively

- Process Logging : Automatic logging of child process termination

- Wildcard Expansion: Support for * and ? wildcards in filenames

## Prerequisites

- GCC/G++ compiler (version 7.0 or higher)

- Unix-like operating system (Linux, macOS, WSL)

- Make build system

## To Run

``` make```

```./myshell```