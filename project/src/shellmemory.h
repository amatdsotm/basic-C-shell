#define MEM_SIZE 1000
void mem_init();
char *mem_get_value(char *var);
void mem_set_value(char *var, char *value);


#ifndef STRUCTS
#define STRUCTS

typedef struct Script {
    //holds each line of a script
    char line[1000][100];
} Script;

typedef struct PCB {
    int PID;
    int start; //points to where we are in line of script
    int len; //length of script
    int index; //program counter
    int jls; //job length score for aging policy
    struct PCB *next;
} PCB;

typedef struct ReadyQueue {
    struct PCB *head;
    struct PCB *tail;
} ReadyQueue;

void add_to_queue(PCB *pcb);
void insert_in_queue(PCB *pcb, PCB *pos);
PCB *remove_from_queue();
void clean(PCB *pcb);
PCB *PCB_init(int pid, int start, int len);
int run_PCB (int n);

#endif

#ifndef VARIABLES
#define VARIABLES

extern Script *lines;
extern ReadyQueue *queue;
#endif