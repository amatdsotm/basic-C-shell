#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "shellmemory.h"
#include "shell.h"

struct memory_struct {
    char *var;
    char *value;
};

struct memory_struct shellmemory[MEM_SIZE];
Script *lines;
ReadyQueue *queue;

//add PCB to queue

PCB *PCB_init(int pid, int start, int len) {
    PCB *pcb = (PCB *) malloc(sizeof(PCB));
    pcb->PID = pid;
    pcb->start = start;
    pcb->len = len;
    pcb->jls = len;
    pcb->index = 0;
    pcb->next = NULL;
}

void add_to_queue(PCB *pcb) {
    if (queue->head == NULL) {
        queue->head = pcb;
        queue->tail = pcb;
    }
    else {
        queue->tail->next = pcb;
        queue->tail = pcb;
    }
    queue->tail->next = NULL;
}

PCB *remove_from_queue() {

    PCB *pcb = queue->head;

    if (pcb == NULL) return NULL; //if empty
    queue->head = pcb->next;
    if (queue->head == NULL) queue->tail == NULL;
    
    return pcb;
}

void insert_in_queue(PCB *pcb, PCB *pos) { //inserts pcb in position after ptr.
    
    if (pos == NULL || pos->next == NULL) { //if tail
        return add_to_queue(pcb);
    }
    else {
        pcb->next = pos->next;
        pos->next = pcb;
    }
}

void clean(PCB *pcb) {
    //remove from Script lines
    pcb->index = 0;
    while (pcb->index < pcb->len) {
        memset((lines->line[pcb->start + pcb->index]), 0, 100);
        pcb->index++;
    }
    free(pcb);
}

int run_PCB (int n) { //reads next n lines of start of queue, or until end. returns -1 if pcb finished
    PCB *pcb = queue->head;
    int i = 0;
    while (i < n) {
        if (pcb->index >= pcb->len) return -1;
        //printf("executing process %d line %d of %d\n", pcb->PID, pcb->index, pcb->len);
        parseInput(lines->line[pcb->start + pcb->index]);
        pcb->index++;
        i++;
    }
    return 0;
}

// Helper functions
int match(char *model, char *var) {
    int i, len = strlen(var), matchCount = 0;
    for (i = 0; i < len; i++) {
        if (model[i] == var[i]) matchCount++;
    }
    if (matchCount == len) {
        return 1;
    } else return 0;
}

// Shell memory functions

void mem_init(){
    int i;
    for (i = 0; i < MEM_SIZE; i++){		
        shellmemory[i].var   = "none";
        shellmemory[i].value = "none";
    }
}

// Set key value pair
void mem_set_value(char *var_in, char *value_in) {
    int i;

    for (i = 0; i < MEM_SIZE; i++){
        if (strcmp(shellmemory[i].var, var_in) == 0){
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
char *mem_get_value(char *var_in) {
    int i;

    for (i = 0; i < MEM_SIZE; i++){
        if (strcmp(shellmemory[i].var, var_in) == 0){
            return strdup(shellmemory[i].value);
        } 
    }
    return "Variable does not exist";
}