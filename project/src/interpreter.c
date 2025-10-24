#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shellmemory.h"
#include "shell.h"
#include <dirent.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

int MAX_ARGS_SIZE = 5;

int badcommand() {
    printf("Unknown Command\n");
    return 1;
}

// For source command only
int badcommandFileDoesNotExist() {
    printf("Bad command: File not found\n");
    return 3;
}

int help();
int quit();
int set(char *var, char *value);
int print(char *var);
int source(char *script);
int badcommandFileDoesNotExist();
int echo(char *var);
int my_mkdir(char *dirname);
int my_touch(char *filename);
int my_ls();
int my_cd(char *dirname);
int exec(char **policies, int n, char *policy, int background);
int isalnum_str(char *s);
int comp_char(const void *a, const void *b);
int comp_pcb(const void *a, const void *b);
int read_script(char *script, int i);
int load_scripts (char **scripts, int n, PCB **pcbs, int background); 
void scheduler(int policy, int n);

// Interpret commands and their arguments
int interpreter(char *command_args[], int args_size) {
    int i;

    if (args_size < 1 || args_size > MAX_ARGS_SIZE) {
        return badcommand();
    }

    for (i = 0; i < args_size; i++) {   // terminate args at newlines
        command_args[i][strcspn(command_args[i], "\r\n")] = 0;
    }

    if (strcmp(command_args[0], "help") == 0) {
        //help
        if (args_size != 1)
            return badcommand();
        return help();

    } else if (strcmp(command_args[0], "quit") == 0) {
        //quit
        if (args_size != 1)
            return badcommand();
        return quit();

    } else if (strcmp(command_args[0], "set") == 0) {
        //set
        if (args_size != 3)
            return badcommand();
        return set(command_args[1], command_args[2]);

    } else if (strcmp(command_args[0], "print") == 0) {
        //print
        if (args_size != 2)
            return badcommand();
        return print(command_args[1]);

    } else if (strcmp(command_args[0], "source") == 0) {
        //source
        if (args_size != 2)
            return badcommand();
        return source(command_args[1]);

    } else if (strcmp(command_args[0], "echo") == 0) {
        //echo
        if (args_size != 2)
            return badcommand();
        return echo(command_args[1]);

    } else if (strcmp(command_args[0], "my_ls") == 0) {
        //ls
        if (args_size != 1)
            return badcommand();
        return my_ls();

    } else if (strcmp(command_args[0], "my_mkdir") == 0) {
        //mkdir
        if (args_size != 2)
            return badcommand();
        return my_mkdir(command_args[1]);

    } else if (strcmp(command_args[0], "my_touch") == 0) {
        //touch
        if (args_size != 2)
            return badcommand();
        return my_touch(command_args[1]);

    } else if (strcmp(command_args[0], "my_cd") == 0) {
        //cd
        if (args_size != 2)
            return badcommand();
        return my_cd(command_args[1]);

    } else if (strcmp(command_args[0], "exec") == 0) {
        //exec
        if (strcmp(command_args[args_size - 1], "#" ) == 0) { //background mode
            if (!(args_size <= 6 && args_size >= 4)) { 
                return badcommand();
            }
            return exec(&command_args[1], args_size -3, command_args[args_size - 2], 1);
        }
        else if (!(args_size <= 5 && args_size >= 3)) { //not background mode
            return badcommand();
        }
        //pass array of scripts [1:args_size - 2], number of scripts, and policy
        return exec(&command_args[1], args_size - 2, command_args[args_size - 1], 0);

    } else
        return badcommand();
}

int help() {

    //note the literal tab characters here for alignment
    char help_string[] = "COMMAND			DESCRIPTION\n \
help			Displays all the commands\n \
quit			Exits / terminates the shell with “Bye!”\n \
set VAR STRING		Assigns a value to shell memory\n \
print VAR		Displays the STRING assigned to VAR\n \
source SCRIPT.TXT	Executes the file SCRIPT.TXT\n \
echo $VAR, echo STRING Displays the STRING assigned to $VAR, or displays STRING\n \
my_ls                  Displays all files and directories in CWD\n \
my_mkdir STRING        Creates a new directory with name STRING \n \
my_touch STRING        Creates a new file with name STRING \n \
my_cd PATH             Changes directory according to PATH \n \
exec PROG1 [PROG2 PROG3] POLICY [#]    Runs PROGS according to POLICY\n ";
    printf("%s\n", help_string);
    return 0;
}

int quit() {
    printf("Bye!\n");

    //free memory- not really necessary but good practice
    free(lines);
    free(queue);
    exit(0);
}

int set(char *var, char *value) {
    // Challenge: allow setting VAR to the rest of the input line,
    // possibly including spaces.

    // Hint: Since "value" might contain multiple tokens, you'll need to loop
    // through them, concatenate each token to the buffer, and handle spacing
    // appropriately. Investigate how `strcat` works and how you can use it
    // effectively here.

    mem_set_value(var, value);
    return 0;
}

int print(char *var) {
    char *val = mem_get_value(var);
    printf("%s\n", val);

    if (strcmp(val, "Variable does not exist") != 0) free(val); //free variable if needed
    return 0;
}

int source(char *script) {
    int i = read_script(script, 0);

    if (i == -1) {
        return badcommandFileDoesNotExist();
    }

    //create a new PCB with lines of script, add to queue and run scheduler (FCFS) to execute it
    PCB *pcb = PCB_init(1, 0, i); 
    add_to_queue(pcb);
    scheduler(0, 0);
    return 0;
}

int echo(char *var) {
    //checks if it is a variable, in which case searches for it in shell memory
    if (*var == '$') {
        char* s = mem_get_value(var + 1);
        if (strcmp(s, "Variable does not exist") == 0) printf("\n");
        else {
            printf("%s\n", s);
            free(s);
        }
    }
    else { //if just a string, just print string
        printf("%s\n", var);
    }
    return 0;
}

int my_mkdir(char *dirname) {
    //checks if variable
    if (*dirname == '$') {
        char* s = mem_get_value(dirname + 1);
        if (strcmp(s, "Variable does not exist") == 0) {
            printf("Bad command: my_mkdir\n");
            return 1;
        }
        else {
            dirname = s;
            free(s);
        }
    }
    //checks if alphanumeric string
    if (!isalnum_str(dirname)) {
        printf("Bad command: my_mkdir\n");
        return 2;
    }

    //make directory
    mkdir(dirname, 0777);
}

int my_touch(char *filename) {
    //checks if alphanumeric string
    if (!isalnum_str(filename)) {
        printf("Bad command: my_touch\n");
        return 2;
    }

    //make a new empty file
    FILE *fptr;
    fptr = fopen(filename, "w");
    fclose(fptr);
}

int my_ls() {
    //use dir stream to get all files and store in dirs
    DIR *dirp = opendir(".");
    struct dirent *dp;
   
    int nitems = 256;
    int size = 100;
    char dirs[nitems][size];
    int i = 0;

    if ((dirp == NULL)) {
        return 1;
    }

    do {
        dp = readdir(dirp);
        if (dp != NULL) {    
            strncpy(dirs[i], dp->d_name, size - 1);
            dirs[i][size - 1] = '\0';
            i++;
        }
    } while (dp != NULL);

    //sort the array of strings
    qsort(dirs, i, sizeof dirs[0], comp_char);

    //print out strings in order
    for (int j = 0; j < i; j++) {
        printf("%s\n", dirs[j]);
    }
    closedir(dirp);
}

int my_cd(char *dirname) {
    //change directory, if fails print error message
    if (chdir(dirname) == 0) return 0;
    else {
        printf("Bad command: my_cd\n");
        return 1;
    }
}

int exec(char **scripts, int n, char *policy, int background) {
    PCB **pcbs;
    int start;
    if (background) {
        pcbs = malloc((n + 1) * sizeof(PCB *)); //extra spot for bash
    }
    else {
        pcbs = malloc(n * sizeof(PCB *));
    }

    if (background) start = load_scripts(scripts, n, pcbs, 1);
    else start = load_scripts(scripts, n, pcbs, 0);

    if (start == -1) {
        free(pcbs);
        return badcommandFileDoesNotExist();
    }

    if (background == 1) { //if background mode
        //take the rest of script input and turn it into a pcb
        char line[MAX_USER_INPUT];
        fgets(line, MAX_USER_INPUT - 1, stdin);
        int stop = start;
   
        while (1) {
            strcpy(lines->line[stop], line); //copy each line into lines
            memset(line, 0, sizeof(line)); //reset line to read in more memory
            stop++;

            if (feof(stdin)) {
                break;
            }
            fgets(line, MAX_USER_INPUT - 1, stdin);
        }
        PCB *pcb = PCB_init(0, start, stop - start); //add pcb to list
        pcbs[0] = pcb;
        n++;

    }

    if (strcmp(policy, "SJF") == 0 || strcmp(policy, "AGING") == 0) { //if SJF or AGING, sort queue by length first
        qsort(pcbs, n, sizeof(PCB *), comp_pcb);
    }

    for (int i = 0; i < n; i++) { //add pcbs to ReadyQueue
        add_to_queue(pcbs[i]);
    }

    //now that queue is ready, run the programs accordingly
    if (strcmp(policy, "RR") == 0) { //If RR run it using a round robin policy (1) every 2 seconds (2)
        scheduler(1, 2);
    }
    else if (strcmp(policy, "RR30") == 0) { //If RR30 run it using a round robin policy (1) every 30 seconds (30)
        scheduler(1, 30);
    }
    else if (strcmp(policy, "AGING") == 0) { //If aging run it using an aging policy (2) (second arg irrelevant)
        scheduler(2, 0);
    }
    else if (strcmp(policy, "FCFS") == 0 || strcmp(policy, "SJF") == 0) { //If SJF or FCFS run it in order it was added to queue (0) (Second arg irrelevant)
        scheduler(0, 0);
    }
    else {
        free(pcbs);
        return badcommand();
    }
    free(pcbs);
}

//HELPER FUNCTIONS

//checks a string is fully alphanumeric
int isalnum_str(char *s) {
    for (char* i = s; *i != '\0'; i++) {
        if (!isalnum(*i)) {
            return 0;
        }
    }
    return 1;
}

//for qsort in my_ls
int comp_char(const void *a, const void *b) {
    const char* ptra = (const char*) a;
    const char* ptrb = (const char*) b;
    return strcmp(ptra, ptrb);
}

//for qsort in SJF and AGING
int comp_pcb(const void *a, const void *b) { //compare based on which has shorter length
    const PCB *pcba = *(const PCB **)a;
    const PCB *pcbb = *(const PCB **)b;
    return (pcba->len - pcbb->len);
}

//Read file and put each line into Script lines starting at i, and return end index of the script
int read_script (char *script, int i) { 
    char line[MAX_USER_INPUT];
    FILE *p = fopen(script, "rt");      // the program is in a file

    if (p == NULL) { //file does not exist
        return -1;
    }

    fgets(line, MAX_USER_INPUT - 1, p);
   
    while (1) {
        strcpy(lines->line[i], line); //copy each line into lines
        memset(line, 0, sizeof(line)); //reset line to read in more memory
        i++;

        if (feof(p)) {
            break;
        }
        fgets(line, MAX_USER_INPUT - 1, p);
    }
    fclose(p);

    return i; //return end index of script
}

//given n scripts, load them into pcbs. return ending index. if background, leave empty space at front
int load_scripts (char **scripts, int n, PCB **pcbs, int background) {
    int start = 0;
    int stop;
    PCB *pcb;

    //go through scripts and read them into Script, then initialize PCBs for each script
    
    //give extra spot at front for background
    int j = 0;

    for (int i = j; i < n; i++) {

        stop = read_script(scripts[i], start);

        if (stop == -1) { //if file does not exist, clean up ReadyQueue and return error message
            while (queue->head != NULL) {
                pcb = remove_from_queue();
                clean(pcb);
            }
            return -1;
        }

        if (background) { //keep extra space
            pcb = PCB_init(i + 1, start, stop - start);
            pcbs[i + 1] = pcb;
        }
        else {
            pcb = PCB_init(i, start, stop - start);
            pcbs[i] = pcb;
        }
        
        start = stop; 
    }
    return stop;
}

//only need n if running policy 1. Runs the scripts in the ready queue according to policy:
//  policy 0: in order of queue
//  policy 1: mode to next in queue every n lines
//  policy 2: aging
void scheduler (int policy, int n) { 
    PCB *ptr;
    if (policy == 0) { //run in order of queue
        while (queue->head != NULL) {
            run_PCB(queue->head->len);
            ptr = remove_from_queue();
            clean(ptr);
        }    
    }
    else if (policy == 1) { //switch jobs every n lines
        int x;

        while (queue->head != NULL) { 
            x = run_PCB(n);
   
            if (x == -1) { // process finished
                ptr = remove_from_queue();
                clean(ptr);
            }
            else { //move to next in queue and add recently run PCB to the back of the queue
                ptr = queue->head;
                queue->head = queue->head->next;
                add_to_queue(ptr);
            }
        }
    }
    else if (policy == 2) { //age every line
        int x;
        PCB* cur;
        int lower; //tracks if there is a lower jls in the queue

        while (queue->head != NULL) {
            lower = 0;
            x = run_PCB(1); //run one line and remove from queue

            ptr = queue->head->next;
            while (ptr != NULL) { //age all jobs in queue except head
                if (ptr->jls > 0) {
                    ptr->jls--;
                    if (ptr->jls < queue->head->jls) { //easier heurestic but leave for now. checks if there is a prioritized process
                        lower = 1;
                    }
                }
                ptr = ptr->next;
            }
            if (x == -1) { //if cur is done, get rid of it
                cur = remove_from_queue();
                clean(cur);
            }
            else if (lower == 1) { //insert cur back in according to ordering by JLS
                cur = remove_from_queue();
                ptr = queue->head;
                while (ptr != NULL && ptr->next != NULL) { 
                    if (cur->jls < ptr->next->jls) {
                        break;
                    }
                    ptr = ptr->next;
                }

                insert_in_queue(cur, ptr);
            }   
        }
    }
}
