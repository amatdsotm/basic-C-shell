#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <unistd.h>
#include "shell.h"
#include "interpreter.h"
#include "shellmemory.h"

int runInput(char ui[]);
int parseInput(char ui[]);

// Start of everything
int main(int argc, char *argv[]) {
    printf("Frame Store Size = %d; Variable Store Size = %d\n", FRAMESIZE, VARMEMSIZE);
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

    //init ready queue
    queue = (ReadyQueue *) malloc(sizeof(ReadyQueue));
    queue->head = NULL;
    //init framestore
    framestore_init();
    //init varstore
    varstore_init();

    int c;

    while((interactive) || ((c = getchar()) != EOF) ) {	//checks if end of file in batch mode	
        if (!interactive) ungetc(c, stdin);

        //if batch, skip $
        if (interactive) printf("%c ", prompt);
       
        // here you should check the unistd library 
        // so that you can find a way to not display $ in the batch mode
        fgets(userInput, MAX_USER_INPUT - 1, stdin);
        char *copy = strdup(userInput);
        errorCode = runInput(copy);
        free(copy); 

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

int runInput(char inp[]) { //parses input into commands delimited by spaces then runs them using parse input
    const char *delim = ";";
    char *tok;
    int errorCode;

    tok = strtok(inp, delim);
    parseInput(tok);
    while ((tok = strtok(NULL, delim)) != NULL) {
        errorCode = parseInput(tok); 
    }
    return errorCode;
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
