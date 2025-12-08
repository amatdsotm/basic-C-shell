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
PCB *read_script(char *script, int pid);
int load_scripts (char **scripts, int n, PCB **pcbs, int background); 
void scheduler(int policy, int n);
int min(int a, int b);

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
            return exec(&command_args[1], args_size - 3, command_args[args_size - 2], 1);
        }
        else if (!(args_size <= 5 && args_size >= 3)) { //not background mode
            return badcommand();
        }
        //pass array of scripts [1:args_size - 2], number of scripts, and policy
        return exec(&command_args[1], args_size - 2, command_args[args_size - 1], 0);

    } else {
        printf("this is the issue");
        if (args_size > 0) printf("%s", command_args[0]);
        else printf("mt");
        return badcommand();
    }
        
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
    free(queue);
    for (int i = 0; i < framestore->lines_n; i++) {
        free(framestore->lines[i]);
    }
    free(framestore->lines);
    free(framestore->ownership);
    free(framestore);

    free(varstore);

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
    PCB* pcb = read_script(script, 0); //create new PCB

    if (pcb == NULL) {
        return badcommandFileDoesNotExist();
    }

    //add to queue and run scheduler (FCFS) to execute it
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
    if (!(strcmp(policy, "SJF") == 0 || strcmp(policy, "AGING") == 0 || strcmp(policy, "RR") == 0 || strcmp(policy, "RR30") == 0 || strcmp(policy, "FCFS") == 0)) {
        return badcommand();
    }
    PCB **pcbs;
    int start;
    pcbs = malloc(n * sizeof(PCB *));
    int status = load_scripts(scripts, n, pcbs, 0);

    if (status == -1) {
        free(pcbs);
        return badcommandFileDoesNotExist();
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
    return (pcba->len - pcbb->len)
    ;
}

//assumes all pages can be loaded at once for a command
PCB *read_script (char *script, int pid) { 
    char line[MAX_LINE_SIZE];
    int len = 0;
    //count number of lines to get length
    FILE *p = fopen(script, "rt");      // the program is in a file
    while (1) {
        if (feof(p)) {
            break;
        }
        memset(line, 0, sizeof(line)); //reset line to read in more memory
        fgets(line, MAX_LINE_SIZE - 1, p); 
        len++;
    }
    fclose(p);

    int *pagetable = malloc(PAGE_TABLE_SIZE * sizeof(int));
    for (int i = 0; i < PAGE_TABLE_SIZE; i++) { //make all pagetable entries -1 to signify no 
        pagetable[i] = -1;
    }

    PCB *pcb = PCB_init(pid, len, strdup(script), pagetable);

    int pages = 2; //number of pages to read initially
    int n = 0; //number of pages loaded for script
    int err; //for errorcode of get_page

    for (int i = 0; i < framestore->frame_n && n < pages && n < len/framestore->frame_size + 1; i++) { //go through each line or until necessary pages written
        if (framestore->ownership[i] == NULL) { //found available page!
            //add lines to page
            get_page(pcb, n * framestore->frame_size, i);
            add_MRU(i);
            n++;
        }
    }
    return pcb;
}

//given n scripts, fill in array of pcbs with their pcbs
int load_scripts (char **scripts, int n, PCB **pcbs, int background) {
    for (int i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < i; j++) { //if same script dont reload into framestore
            if (strcmp(scripts[i], scripts[j]) == 0) {
                found = 1;
                PCB *pcb = PCB_init(i, pcbs[j]->len, pcbs[j]->filename, pcbs[j]->pagetable);
                pcbs[i] = pcb;
                break;
            }  
        }
        if (found) {
            break;
        }
        PCB *pcb = read_script(scripts[i], i);

        if (pcb == NULL) {
            for (int j = 0; j < i; j++) {
                clean(pcbs[j]);
            }
            return -1;
        }

        pcbs[i] = pcb;
    }
    return 0;
}

//only need n if running policy 1. Runs the scripts in the ready queue according to policy:
//  policy 0: in order of queue
//  policy 1: mode to next in queue every n lines
//  policy 2: aging
void scheduler (int policy, int n) { 
    PCB *ptr;
    if (policy == 0) { //run in order of queue
        while (queue->head != NULL) {
            ptr = run_PCB(queue->head->len);
            if (ptr != NULL && ptr->page_fault) {
                page_fault(ptr);
                add_to_queue(ptr);
            }
        }    
    }
    else if (policy == 1) { //switch jobs every n lines
        while (queue->head != NULL) { 
            ptr = run_PCB(n);
            if (ptr != NULL) { // if process unfinished, add recently run PCB to the back of the queue
                if (ptr->page_fault) { // if page faulted, need to load new page
                    page_fault(ptr);
                }
                add_to_queue(ptr);
            }
        }
    }
    else if (policy == 2) { //age every line
        PCB *cur;
        int lower; //tracks if there is a lower jls in the queue

        while (queue->head != NULL) {
            lower = 0;
            cur = run_PCB(1); //run one line and remove from queue

            ptr = queue->head;
            while (ptr != NULL && cur != NULL) { //age all jobs in queue except head
                if (ptr->jls > 0) {
                    ptr->jls--;
                    if (ptr->jls < cur->jls) { //easier heurestic but leave for now. checks if there is a prioritized process
                        lower = 1;
                    }
                }
                ptr = ptr->next;
            }
            if (lower == 1) { //insert cur back in according to ordering by JLS
                ptr = queue->head;
                while (ptr != NULL && ptr->next != NULL) { 
                    if (cur->jls < ptr->next->jls) {
                        break;
                    }
                    ptr = ptr->next;
                }
                insert_in_queue(cur, ptr);
            }
            else {
                queue->head = cur;
                if (cur->next == NULL) queue->tail = cur;
            }   
        }
    }
}

//helper min function returns minimum between two numbers
int min(int a, int b) {
    if (a < b) return a;
    else return b;
}