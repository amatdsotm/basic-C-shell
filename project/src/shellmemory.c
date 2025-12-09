#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "shellmemory.h"
#include "shell.h"

ReadyQueue *queue;
FrameStore *framestore;
VarStore *varstore;
//PCB FUNCTIONS

//Initialize PCB. When done with PCB, should run clean() after
PCB *PCB_init(int pid, int len, char *filename, int *pagetable) {
    PCB *pcb = (PCB *) malloc(sizeof(PCB)); 
    pcb->PID = pid; //PID number
    pcb->len = len; //length of program
    pcb->jls = len; //job length score
    pcb->index = 0; //program counter
    pcb->next = NULL; //next in ReadyQueue
    pcb->filename = strdup(filename); //name of the process
    pcb->pagetable = pagetable;
    pcb->page_fault = 0;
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
    //check no other pcbs in queue need process
    int needed = 0;
    int index;
    for (PCB *ptr = queue->head; ptr != NULL; ptr = ptr->next) {
        if (strcmp(ptr->filename, pcb->filename) == 0) {
            needed = 1;
            break; 
        }
    }
    //remove script lines
    if (!needed) {
        free(pcb->filename);
        free(pcb->pagetable);
    }
    free(pcb);
}

//reads next n lines of start of queue, or until end
//removes PCB from start of queue and returns it, unless finished in which case returns NULL (pcb only cleaned once pages all evicted)

PCB *run_PCB (int n) { 
    PCB *pcb = remove_from_queue();
    int index;
    int page;
    int shift;
    char *cmd;

    for (int i = 0; i < n; i++) { //for next n lines
        if (pcb->index >= pcb->len) { //if pcb finished
            return NULL;
        }
        //if index points to invalid entry in pagetable, it is a pagefault
        if (pcb->pagetable[pcb->index/framestore->frame_size] == -1) {
            pcb->page_fault = 1; //signal pagefault
            return pcb;
        }
        //get index with pagetable
        page = pcb->pagetable[pcb->index/framestore->frame_size];
        shift = pcb->index % framestore->frame_size;
        index = page * framestore->frame_size + shift;
        cmd = strdup(framestore->lines[index]);
        parseInput(strdup(framestore->lines[index])); //run input
        free(cmd);
        if (shift == 0) update_MRU(page);//update LRU
        pcb->index++;
    }
    if (pcb->index >= pcb->len) { //check if its done
        return NULL;
    }
    else return pcb;
}

//LRU FUNCTIONS
int get_LRU() { //get least recently used page
    if (framestore->lru->tail == NULL) return -1;
    UNode *node = framestore->lru->tail; //get tail
    int page = node->page;

    framestore->lru->tail = framestore->lru->tail->prev; //make prev in line new tail
    if (framestore->lru->tail != NULL) {
        framestore->lru->tail->next = NULL;
    }
    else {
        framestore->lru->head = NULL; //if now empty, update head
    }

    free(node);
    return page;
}

void add_MRU(int page) { //add most recently used page
    UNode *node = (UNode *) malloc(sizeof(UNode));
    node->page = page;
    node->prev = NULL;
    node->next = framestore->lru->head;

    framestore->lru->head = node;
    if (node->next != NULL) { //not adding to empty list
        node->next->prev = node;
    }
    else {
        framestore->lru->tail = node;
    }
    
}

void update_MRU(int page) { //make a page the most recently used
    UNode *ptr = framestore->lru->head;
    while (ptr != NULL) {
        if (ptr->page == page) { //found page
            if (ptr == framestore->lru->head) break; //if head, nothing to do
            else if (ptr == framestore->lru->tail) { //if tail, need to update tail
                framestore->lru->tail = ptr->prev;
                framestore->lru->tail->next = NULL;
            }
            else { //in the middle, need to update surrounding nodes
                ptr->prev->next = ptr->next;
                ptr->next->prev = ptr->prev;
            }
            ptr->prev = NULL;
            ptr->next = framestore->lru->head;
            ptr->next->prev = ptr;
            framestore->lru->head = ptr;
        }
        ptr = ptr->next;
    }
    return;
}

//PAGE FUNCTIONS

//load a page at pagenumber from pcb starting from index
//return 0 upon success
int get_page(PCB *pcb, int index, int pagenumber) {
    FILE *p = fopen(pcb->filename, "rt");
    char line[MAX_LINE_SIZE];

    if (p == NULL) { //file does not exist
        return 1;
    }
    fgets(line, MAX_LINE_SIZE - 1, p);
    for (int i = 0; i < index; i++) { //read all lines before to get to next line to read in
        if (feof(p)) { //reached end of file before we could get to index
            fclose(p);
            return 2;
        }
        memset(line, 0, sizeof(line)); //reset line to read in more memory
        fgets(line, MAX_LINE_SIZE - 1, p); //get next line
    }

    pcb->pagetable[index/framestore->frame_size] = pagenumber;
    framestore->ownership[pagenumber] = pcb;

    for (int i = 0; i < framestore->frame_size; i++) { //now can read page in
        strcpy(framestore->lines[pagenumber * framestore->frame_size + i], line);
        if (feof(p)) {
            break;
        }
        memset(line, 0, sizeof(line)); //reset line to read in more memory
        fgets(line, MAX_LINE_SIZE - 1, p); //get next line
    }
    fclose(p);
    return 0;
}

//clear out page at pagenumber, updating necessary pagetables and ownership and cleaning if ready
void evict_page(int pagenumber) {
    char *line;
    //update pagetable of corresponding pcb
    
    PCB *pcb = framestore->ownership[pagenumber];
    int needed = 0; //to see if it has any pages in framestore

    for (int i = 0; i < PAGE_TABLE_SIZE; i++) {
        if (pcb->pagetable[i] == pagenumber) {
            pcb->pagetable[i] = -1;
        }
        else if (pcb->pagetable[i] != -1) {
            needed = 1;
        }
    }
    framestore->ownership[pagenumber] = NULL;

    //if pcb is done running and there are no more other pages in framestore, can run clean on it
    if (pcb->index >= pcb->len && !needed) {
        clean(pcb);
    }
    
    printf(" Victim page contents:\n\n");
    for (int i = 0; i < framestore->frame_size; i++) { //now can read page in
        line = framestore->lines[pagenumber * framestore->frame_size + i];
        printf("%s", line);
        if (strchr(line, '\n') == NULL) printf("\n");
        memset(line, 0, MAX_LINE_SIZE);
    }
    printf("\nEnd of victim page contents.\n");
}

//reads in next page of pcb, evicting pages as necessary
void page_fault(PCB *pcb) {
    printf("Page fault!");
    for (int i = 0; i < framestore->frame_n; i++) { //look for free page!
        if (framestore->ownership[i] == NULL) {
            get_page(pcb, pcb->index, i);
            add_MRU(i);
            printf("\n");
            return;
        }
    }
    //if no free pages, need to evict
    int page = get_LRU();
    evict_page(page);
    get_page(pcb, pcb->index, page);
    add_MRU(page);
    pcb->page_fault = 0; 
    return;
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

void framestore_init() {
    framestore = (FrameStore *) malloc(sizeof(FrameStore));
    framestore->frame_size = 3;
    framestore->frame_n = FRAMESIZE/3;
    framestore->lines_n = FRAMESIZE;
    framestore->lines = malloc(framestore->lines_n * sizeof(char *));
    for (int i = 0; i < framestore->lines_n; i++) {
        framestore->lines[i] = malloc(MAX_LINE_SIZE);
    }
    framestore->ownership = malloc(framestore->frame_n * sizeof(PCB *));
    for (int i = 0; i < framestore->frame_n; i++) {
        framestore->ownership[i] = NULL;
    }
    framestore->lru = (LRU *) malloc(sizeof(LRU));
    framestore->lru->head = NULL;
    framestore->lru->tail = NULL;

}

void varstore_init(){ //ensures every slot in shell memory is initialized to none
    varstore = (VarStore *) malloc(sizeof(VarStore));
    varstore->var_mem_size = VARMEMSIZE;

     for (int i = 0; i < VARMEMSIZE; i++) {
        varstore->memory[i].var   = "none";
        varstore->memory[i].value = "none";
    }
}

// Set key value pair
void mem_set_value(char *var_in, char *value_in) { //Given a var and value, writes to shell memory that variable and associated valueOverwrite existing variables if needed
    int i;

    //Overwriting existing variable if it exists
    for (i = 0; i < VARMEMSIZE; i++){
        if (strcmp(varstore->memory[i].var, var_in) == 0){ //check if var in shell memory matches
            free(varstore->memory[i].value);
            varstore->memory[i].value = strdup(value_in);
            return;
        } 
    }

    //Value does not exist, need to find a free spot.
    for (i = 0; i < VARMEMSIZE; i++){
        if (strcmp(varstore->memory[i].var, "none") == 0){ 
            varstore->memory[i].var   = strdup(var_in);
            varstore->memory[i].value = strdup(value_in);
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
        if (strcmp(varstore->memory[i].var, var_in) == 0){
            return strdup(varstore->memory[i].value);
        } 
    }
    return "Variable does not exist";
}