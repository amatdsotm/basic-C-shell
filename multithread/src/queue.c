/* queue.c */
#include "queue.h"
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>


struct queue *make_queue() {
    //allocate memory for queue, initialize semaphores and mutex, and define other attributes
    struct queue *q = malloc(sizeof(struct queue)); 
    sem_init(&(q->empty), 0, 0);
    pthread_mutex_init(&(q->lock), NULL);
    q->head = NULL;
    q->tail = NULL;
    q->size = 0;

    return q;
    // TODO: Allocate memory and initialize synchronization mechanisms
}

void enqueue(struct queue *q, void *item) {
    pthread_mutex_lock(&(q->lock));
    queue_node_t *node = malloc(sizeof(queue_node_t));
    node->next = NULL; //last node
    node->item = item;
    
    //isolate sems (need to put in while loop??)
    //pthread_mutex_unlock(&(q->lock));

    //pthread_mutex_lock(&(q->lock));
    //maybe isolate all of this hehe
    if (q->size == 0) { //if empty, make it the head, with no previous node //isolate 
        node->prev = NULL;
        q->head = node; //isolate
    }
    else { //else, add it to the queue
        node->prev = q->tail; //isolate
        q->tail->next = node;
    }
    q->tail = node; //add it to the tail //isolate 
    q->size++;
    pthread_mutex_unlock(&(q->lock));
    sem_post(&(q->empty));
    // TODO: Add item to the queue and update necessary pointers
}

void *dequeue(struct queue *q) {
    sem_wait(&(q->empty));
    pthread_mutex_lock(&(q->lock));
    queue_node_t *node = q->head; //get head of queue and make new head
    q->head = q->head->next;

    if (q->size == 1) { //if last thing in queue, then no tail now
        q->tail = NULL;
    }
    else { //else make head now have no prev
        q->head->prev = NULL;
    }
    q->size--;

    pthread_mutex_unlock(&(q->lock));

    void *item = node->item;
    free(node);
    return item;
    // TODO: Retrieve an item while ensuring thread safety
}

void destroy_queue(struct queue *q) {
    //destroy semaphore and mutex, and free memory allocated for queue
    //user should ensure all items in queue have been freed already
    sem_destroy(&(q->empty));
    pthread_mutex_destroy(&(q->lock));
    free(q);
    // TODO: Clean up allocated resources and synchronization mechanisms
}
