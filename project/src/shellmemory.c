#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "shellmemory.h"
#include "shell.h"

struct memory_struct { //every slot in shell memory as a variable with an associated value
    char *var;
    char *value;
};

struct memory_struct shellmemory[MEM_SIZE];
Script *lines;
ReadyQueue *queue;

//PCB FUNCTIONS

//Initialize PCB. When done with PCB, should run clean() after
PCB *PCB_init(int pid, int start, int len) {
    PCB *pcb = (PCB *) malloc(sizeof(PCB)); 
    pcb->PID = pid; //PID number
    pcb->start = start; //index in Script where it starts
    pcb->len = len; //length of program
    pcb->jls = len; //job length score
    pcb->index = 0; //program counter
    pcb->next = NULL; //next in ReadyQueue
}

//add pcb to ReadyQueue
void add_to_queue(PCB *pcb) { 
    if (queue->head == NULL) { //if queue is empty, add to head directly
        queue->head = pcb;
        queue->tail = pcb;
    }
    else { //otherwise, add to end
        queue->tail->next = pcb;
        queue->tail = pcb;
    }
    queue->tail->next = NULL;
}

//remove pcb at head of ReadyQueue. If done with PCB, should run clean() after
PCB *remove_from_queue() { 
    PCB *pcb = queue->head;

    if (pcb == NULL) {
        return NULL; //if empty
    }

    queue->head = pcb->next; //otherwise, take head and make next in line the head

    if (queue->head == NULL) { //if queue now empty
        queue->tail == NULL;
    }

    return pcb;
}

//inserts pcb in position after pt
void insert_in_queue(PCB *pcb, PCB *pos) {
    if (pos == NULL || pos->next == NULL) { //if tail
        return add_to_queue(pcb);
    }
    else {
        pcb->next = pos->next;
        pos->next = pcb;
    }
}

//given a pcb, removes it from Script lines and frees allocated memory
void clean(PCB *pcb) { 
    pcb->index = 0;
    while (pcb->index < pcb->len) {
        memset((lines->line[pcb->start + pcb->index]), 0, 100);
        pcb->index++;
    }
    free(pcb);
}

//reads next n lines of start of queue, or until end. returns -1 if pcb finished
int run_PCB (int n) { 
    PCB *pcb = queue->head;
    int i = 0;

    while (i < n) { //for next n lines
        if (pcb->index >= pcb->len) return -1; //if pcb finished

        parseInput(lines->line[pcb->start + pcb->index]); //run line i

        pcb->index++;
        i++;

    }
    if (pcb->index >= pcb->len) return -1; //check if its done
    else return 0;
}

// Helper functions
int match(char *model, char *var) { //checks if every character matches between model and var
    int i, len = strlen(var), matchCount = 0;
    for (i = 0; i < len; i++) {
        if (model[i] == var[i]) matchCount++;
    }
    if (matchCount == len) {
        return 1;
    } else return 0;
}

// Shell memory functions

void mem_init(){ //ensures every slot in shell memory is initialized to none
    int i;
    for (i = 0; i < MEM_SIZE; i++){		
        shellmemory[i].var   = "none";
        shellmemory[i].value = "none";
    }
}

// Set key value pair
void mem_set_value(char *var_in, char *value_in) { //Given a var and value, writes to shell memory that variable and associated valueOverwrite existing variables if needed
    int i;

    //Overwriting existing variable if it exists
    for (i = 0; i < MEM_SIZE; i++){
        if (strcmp(shellmemory[i].var, var_in) == 0){ //check if var in shell memory matches
            free(shellmemory[i].value);
            shellmemory[i].value = strdup(value_in);
            return;
        } 
    }

    //Value does not exist, need to find a free spot.
    for (i = 0; i < MEM_SIZE; i++){
        if (strcmp(shellmemory[i].var, "none") == 0){ 
            shellmemory[i].var   = strdup(var_in);
            shellmemory[i].value = strdup(value_in);
            return;
        } 
    }

    return;
}

//get value based on input key
//whenever mem_get_value is called, memory is allocated
//When this function is used, value returned by this function must be freed
char *mem_get_value(char *var_in) {
    int i;

    for (i = 0; i < MEM_SIZE; i++){ //looks through all of memory for match with var and var_in
        if (strcmp(shellmemory[i].var, var_in) == 0){
            return strdup(shellmemory[i].value);
        } 
    }
    return "Variable does not exist";
}