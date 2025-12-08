#define MEM_SIZE 1000
#define PAGE_TABLE_SIZE 26
void varstore_init();
void framestore_init();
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
    int len; //length of script
    int index; //program counter
    int jls; //job length score for aging policy
    struct PCB *next;
    char *filename;
    int *pagetable;
    int page_fault; //used to signal that there is a page fault, ie the page that is supposed to be run is missing
} PCB;

typedef struct ReadyQueue {
    struct PCB *head;
    struct PCB *tail;
} ReadyQueue;

typedef struct UNode {
    int page; //holds the pagenumber it is referring to
    struct UNode *next;
    struct UNode *prev;
} UNode;

typedef struct LRU { //linked list holding MRU at head, LRU at tail
    struct UNode *head;
    struct UNode *tail;
} LRU;

typedef struct FrameStore {
    int frame_size; //per frame, how many lines it holds
    int frame_n; //number of frames
    int lines_n; //number of lines total (frame size x frame n)
    char **lines; //array of strings to hold scripts
    PCB **ownership; //for each index, has program that pagenumber belongs to. NULL if available
                     //not a problem for pcbs with shared program as they share pagetables too
    LRU *lru;
} FrameStore;

typedef struct memory_struct { //every slot in shell memory as a variable with an associated value
    char *var;
    char *value;
} memory_struct;

typedef struct VarStore {
    memory_struct memory[VARMEMSIZE];
    int var_mem_size;

} VarStore;

int get_LRU();
void add_MRU(int page);
void update_MRU(int page);

void page_fault(PCB *pcb);
int get_page(PCB *pcb, int index, int pagenumber);

void add_to_queue(PCB *pcb);
void insert_in_queue(PCB *pcb, PCB *pos);
PCB *remove_from_queue();
void clean(PCB *pcb);
PCB *PCB_init(int pid, int len, char *filename, int *pagetable);
PCB *run_PCB (int n);

#endif

#ifndef VARIABLES
#define VARIABLES

extern ReadyQueue *queue;
extern FrameStore *framestore;
extern VarStore *varstore;
#endif