#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include "queue_sem.h"
#define BUFFER_SIZE 10

// --- Producer-Consumer Globals ---
queue_sem_t mutex;
queue_sem_t empty;
queue_sem_t full;

int buffer[BUFFER_SIZE];
int in = 0;
int out = 0;

void* producer(void* arg) {
    long id = (long)arg;
    while(true) {
        int item = (id * 100); // Generate a unique item

        queue_wait(&empty); // wait until empty>0 and then decrement 'empty'
        queue_wait(&mutex); // acquire lock

        /* add data to buffer */
        buffer[in] = item;
        printf("[Producer %ld] Inserted Item %d at index %d\n", id, item, in);
        in = (in + 1) % BUFFER_SIZE;

        printf("[Producer %ld] empty=%d, full=%d\n", id, empty.value, full.value);
        queue_signal(&mutex); // release lock
        queue_signal(&full);  // increment 'full'

        sleep(1); // Simulate time taken to produce
    }
    return NULL;
}

void* consumer(void* arg) {
    long id = (long)arg;
    while(true) {
        queue_wait(&full);  // wait until full>0 and then decrement 'full'
        queue_wait(&mutex); // acquire lock
        // sleep(1);
        /* remove data from buffer */
        int item = buffer[out];
        printf("[Consumer %ld] Consumed Item %d from index %d\n", id, item, out);
        out = (out + 1) % BUFFER_SIZE;

        printf("[Consumer %ld] empty=%d, full=%d\n", id, empty.value, full.value);
        queue_signal(&mutex); // release lock
        queue_signal(&empty); // increment 'empty'

        sleep(1); // Simulate time taken to consume (slower than producer)
    }
    return NULL;
}

int main() {
    // Initialize semaphores
    queue_sem_init(&mutex, 1);             // Binary semaphore for buffer lock
    queue_sem_init(&empty, BUFFER_SIZE);   // Initially, all slots are empty
    queue_sem_init(&full, 0);              // Initially, 0 slots are full

    pthread_t producers[10], consumers[10];

    printf("Starting Producer-Consumer simulation...\n\n");

    // Create 3 producers and 3 consumers
    for (long i = 0; i < 10; i++) {
        pthread_create(&producers[i], NULL, producer, (void*)(i + 1));
    }
    for (long i = 0; i < 10; i++) {
        pthread_create(&consumers[i], NULL, consumer, (void*)(i + 1));
    }

    // Wait for all threads to finish
    for (int i = 0; i < 10; i++) {
        pthread_join(producers[i], NULL);
        pthread_join(consumers[i], NULL);
    }

    printf("\nSimulation complete.\n");
    return 0;
}
