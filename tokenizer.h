#ifndef tokenizer_h
#define tokenizer_h 


#include <string>
#include <vector>

enum TokenType
{
    TOKEN_COMMAND,    // first part in command ex:'ls'
    TOKEN_ARGUMENT,   // second part in command
    TOKEN_REDIRECT,  
    TOKEN_APPEND,   
    TOKEN_INPUT,     
    TOKEN_ERROR,    
    TOKEN_PIPE,       
    TOKEN_BACKGROUND, 
    TOKEN_REDIRECT_AND_ERROR,
    TOKEN_EOF,       // end of input
};

struct Token // a single token
{
    TokenType type; //type of token get it from the enum 
    std::string value; //actual text ex:'ls'
};

std::vector<Token> tokenize(const std::string &input); // returns a vector of token objects

#endif
