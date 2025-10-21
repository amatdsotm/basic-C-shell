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
int exec(char **policies, int n, char *policy);
int isalnum_str(char *s);
int comp_char(const void *a, const void *b);
int comp_pcb(const void *a, const void *b);
int read_script(char *script, int i);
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
        if (args_size != 2)
            return badcommand();
        return print(command_args[1]);

    } else if (strcmp(command_args[0], "source") == 0) {
        if (args_size != 2)
            return badcommand();
        return source(command_args[1]);

    } else if (strcmp(command_args[0], "echo") == 0) {
        if (args_size != 2)
            return badcommand();
        return echo(command_args[1]);

    } else if (strcmp(command_args[0], "my_ls") == 0) {
        if (args_size != 1)
            return badcommand();
        return my_ls();

    } else if (strcmp(command_args[0], "my_mkdir") == 0) {
        if (args_size != 2)
            return badcommand();
        return my_mkdir(command_args[1]);

    } else if (strcmp(command_args[0], "my_touch") == 0) {
        if (args_size != 2)
            return badcommand();
        return my_touch(command_args[1]);

    } else if (strcmp(command_args[0], "my_cd") == 0) {
        if (args_size != 2)
            return badcommand();
        return my_cd(command_args[1]);

    } else if (strcmp(command_args[0], "exec") == 0) {
        if (!(args_size <= 5 && args_size >= 3)) {
            return badcommand();
        }
        return exec(&command_args[1], args_size - 2, command_args[args_size - 1]);

    } else
        return badcommand();
}

int help() {

    // note the literal tab characters here for alignment
    char help_string[] = "COMMAND			DESCRIPTION\n \
help			Displays all the commands\n \
quit			Exits / terminates the shell with “Bye!”\n \
set VAR STRING		Assigns a value to shell memory\n \
print VAR		Displays the STRING assigned to VAR\n \
source SCRIPT.TXT	Executes the file SCRIPT.TXT\n ";
    printf("%s\n", help_string);
    return 0;
}

int quit() {
    printf("Bye!\n");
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
    printf("%s\n", mem_get_value(var));
    return 0;
}

int source(char *script) {
    int i = read_script(script, 0);

    if (i == -1) {
        return badcommandFileDoesNotExist();
    }

    PCB *pcb = PCB_init(1, 0, i); 
    add_to_queue(pcb);
    scheduler(0, 0);
    return 0;
}

int echo(char *var) {
    //checks if variable
    if (*var == '$') {
        char* s = mem_get_value(var + 1);
        if (strcmp(s, "Variable does not exist") == 0) printf("\n");
        else printf("%s\n", s);
    }
    else {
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
        else dirname = s;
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
    //use dir stream to get all files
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
    qsort(dirs, i, sizeof dirs[0], comp_pcb);

    //print out strings in order
    for (int j = 0; j < i; j++) {
        printf("%s\n", dirs[j]);
    }
    closedir(dirp);
}

int my_cd(char *dirname) {
     if (chdir(dirname) == 0) return 0;
     else {
        printf("Bad command: my_cd\n");
        return 1;
     }
}

int exec(char **scripts, int n, char *policy) {
    if (strcmp(policy, "FCFS") == 0 || strcmp(policy, "SJF") == 0 || strcmp(policy, "RR") == 0 || strcmp(policy, "RR30") == 0 || strcmp(policy, "AGING") == 0)  {

        PCB *pcbs[n];
        int start = 0;
        int stop;
        PCB *pcb;

        for (int i = 0; i < n; i++) {

            stop = read_script (scripts[i], start);

            if (stop == -1) { //if file does not exist
                while (queue->head != NULL) {
                    pcb = remove_from_queue();
                    clean(pcb);
                }
                return badcommandFileDoesNotExist();
            }

            pcb = PCB_init(i, start, stop - start);
            pcbs[i] = pcb;
            start = stop; 
        }

        if (strcmp(policy, "SJF") == 0 || strcmp(policy, "AGING") == 0) { //if SJF or AGING, sort queue by length first
            qsort(pcbs, n, sizeof(PCB *), comp_pcb);
        }

        for (int i = 0; i < n; i++) {
            add_to_queue(pcbs[i]);
        }

        if (strcmp(policy, "RR") == 0) {
            scheduler(1, 2);
        }
        else if (strcmp(policy, "RR30") == 0) {
            scheduler(1, 30);
        }
        else if (strcmp(policy, "AGING") == 0) {
            scheduler(2, 0);
        }
        else {
            scheduler(0, 0);
        }
    }

    else {
        return badcommand();
    }
}

//HELPER FUNCTIONS

//checks a string is fully alphanumeric
int isalnum_str(char *s) {
    for (char* i = s; *s != '\0'; s++) {
        if (!isalnum(*s)) {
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

//for qsort in SJF
int comp_pcb(const void *a, const void *b) {
    const PCB *pcba = *(const PCB **)a;
    const PCB *pcbb = *(const PCB **)b;
    return (pcba->len - pcbb->len);
}


int read_script (char *script, int i) {
    char line[MAX_USER_INPUT];
    FILE *p = fopen(script, "rt");      // the program is in a file

    if (p == NULL) {
        return -1;
    }

    fgets(line, MAX_USER_INPUT - 1, p);
   
    while (1) {
        //errCode = parseInput(line);     // which calls interpreter()
        strcpy(lines->line[i], line);
        memset(line, 0, sizeof(line));
        i++;

        if (feof(p)) {
            break;
        }
        fgets(line, MAX_USER_INPUT - 1, p);
    }
    fclose(p);

    return i;
}

void scheduler (int policy, int n) { //only need n if running policy 1
    PCB *ptr;
    if (policy == 0) { //run in order of queue
        while (queue->head != NULL) {
            run_PCB(queue->head->len);
            ptr = remove_from_queue();
            clean(ptr);
        }    
    }
    else if (policy == 1) { //switch jobs every n lines
        // PCB *prev = NULL;
        int x;

        while (queue->head != NULL) { 
            //edited solution
            x = run_PCB(n);
   
            if (x == -1) { // process finished
                printf("done process %d\n", queue->head->PID);
                ptr = remove_from_queue();
                clean(ptr);
            }
            else {
                ptr = queue->head;
                queue->head = queue->head->next;
                add_to_queue(ptr);
            }
        }
    }
    else if (policy == 2) { //age every line
        int x;
        PCB* cur;

        while (queue->head != NULL) {
            x = run_PCB(1);
            cur = remove_from_queue();
            ptr = queue->head;

            while (ptr != NULL) { //age all jobs in queue
                if (ptr->jls > 0) {
                    ptr->jls--;
                }
                ptr = ptr->next;
            }
            if (x == -1) {
                clean(cur);
            }
            else { //insert cur back in  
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
