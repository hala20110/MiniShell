
#ifndef command_h
#define command_h

struct SimpleCommand //handles simple command
{
	int _numberOfAvailableArguments;
	int _numberOfArguments;
	char **_arguments; //array of arg strings

	SimpleCommand(); //constructor
	void insertArgument(char *argument);
};

struct Command //handles multiple commands with pipes
{
	int _numberOfAvailableSimpleCommands;
	int _numberOfSimpleCommands;
	SimpleCommand **_simpleCommands; //array of simplecommands pointers
	//redirection files
	char *_outFile;
	char *_inputFile;
	char *_errFile;
	//flags
	int  _out_error; // 1 if >>& (redirect both o/p+errors) 0 o.w
	int _background;// 1 if &(runs in bckgrnd) 0 o.w
	int _append;// 1 if >>(append) 0 o.w

	//methods
	void prompt();
	void print();
	void execute();
	void clear(); // restes for next command

	Command(); //consrtuctor
	void insertSimpleCommand(SimpleCommand *simpleCommand);

	//global instances for tracking 
	static Command _currentCommand;
	static SimpleCommand *_currentSimpleCommand;
};

#endif
