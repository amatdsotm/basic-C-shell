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
    printf("Shell version 1.4 created December 2024\n");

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
        fgets(userInput, MAX_USER_INPUT-1, stdin);

        //parse into several commands if needed
        char delimiter[] = ";";
        char* token;
        token = strtok(userInput, delimiter);

        while (token) {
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
    char tmp[200], *words[100];                            
    int ix = 0, w = 0;
    int wordlen;
    int errorCode;
    for (ix = 0; inp[ix] == ' ' && ix < 1000; ix++); // skip white spaces
    while (inp[ix] != '\n' && inp[ix] != '\0' && ix < 1000) {
        // extract a word
        for (wordlen = 0; !wordEnding(inp[ix]) && ix < 1000; ix++, wordlen++) {
            tmp[wordlen] = inp[ix];                        
        }
        tmp[wordlen] = '\0';
        words[w] = strdup(tmp);
        w++;
        if (inp[ix] == '\0') break;
        ix++; 
    }
    errorCode = interpreter(words, w);
    return errorCode;
}
