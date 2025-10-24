#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <unistd.h>
#include "shell.h"
#include "interpreter.h"
#include "shellmemory.h"

int parseInput(char ui[]);
// Start of everything
int main(int argc, char *argv[]) {
    printf("Shell version 1.4 created December 2024\n\n");

    //checks if batch
    int fd = STDIN_FILENO;
    int interactive = isatty(fd);

    char prompt = '$';  				// Shell prompt
    char userInput[MAX_USER_INPUT];		// user's input stored here
    int errorCode = 0;					// zero means no error, default

    //init user input
    for (int i = 0; i < MAX_USER_INPUT; i++) {
        userInput[i] = '\0';
    }
    
    //init shell memory
    mem_init();

    //init script memory
    lines = (Script *) malloc(sizeof(Script));

    //init ready queue
    queue = (ReadyQueue *) malloc(sizeof(ReadyQueue));
    queue->head = NULL;

    int c;

    while((interactive) || ((c = getchar()) != EOF) ) {	//checks if end of file in batch mode	
        if (!interactive) ungetc(c, stdin);

        //if batch, skip $
        if (interactive) printf("%c ", prompt);
       
        // here you should check the unistd library 
        // so that you can find a way to not display $ in the batch mode
        fgets(userInput, MAX_USER_INPUT - 1, stdin);

        //parse into several commands if needed
        char delimiter[] = ";";
        char* token;
        token = strtok(userInput, delimiter);

        while (token) { //parse each of these commands and run them
            errorCode = parseInput(token); 
            token = strtok(NULL, delimiter);
        }

        if (errorCode == -1) exit(99);	// ignore all other errors
        memset(userInput, 0, sizeof(userInput));
    }

    return 0;
}

int wordEnding(char c) {
    // You may want to add ';' to this at some point,
    // or you may want to find a different way to implement chains.
    return c == '\0' || c == '\n' || c == ' ';
}

int parseInput(char inp[]) {

    //parses input into array of words delimited by spaces
    //then passes it to interpreter to run the commands
    char tmp[200], *words[100];                            
    int ix = 0, w = 0;
    int wordlen;
    int errorCode;

    for (ix = 0; inp[ix] == ' ' && ix < 1000; ix++); // skip white spaces
    while (inp[ix] != '\n' && inp[ix] != '\0' && ix < 1000) {
        // extract a word and store it in tmp
        for (wordlen = 0; !wordEnding(inp[ix]) && ix < 1000; ix++, wordlen++) {
            tmp[wordlen] = inp[ix];                        
        }
        tmp[wordlen] = '\0'; //terminate word
        words[w] = strdup(tmp); //allocate memory for that word and store it in words
        w++;
        if (inp[ix] == '\0') break;
        ix++; 
    }
    //once array of parsed words has been created, pass to interpreter (like argv argc)
    errorCode = interpreter(words, w);

    for (int i = 0; i < w; i++) { //after interpretation, free memory
        free(words[i]);
    }
    return errorCode;
}
