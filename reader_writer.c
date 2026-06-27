#include <stdio.h>
#include <stdatomic.h>
#include <pthread.h>
#include <unistd.h>
#include "queue_sem.h"

// --- Reader-Writer Globals ---
queue_sem_t mutex;
queue_sem_t wrt;
int readcnt = 0;
int shared_data = 0; // The resource being read/written

void* writer(void* arg) {
    long id = (long)arg;
    for (int i = 0; i < 2; i++) {
        // Writer requests for critical section
        queue_wait(&wrt);

        // Performs the write
        shared_data += 10;
        printf("[Writer %ld] Writing... shared_data is now %d\n", id, shared_data);
        sleep(1); // Simulate time taken to write

        queue_signal(&wrt);

        sleep(1);
    }
    return NULL;
}

void* reader(void* arg) {
    long id = (long)arg;
    for (int i = 0; i < 3; i++) {
        queue_wait(&mutex);
        readcnt++;
        if (readcnt == 1) {
            queue_wait(&wrt); // This ensures no writer can write (shared_data) if there is even one reader
        }
        queue_signal(&mutex); // Other readers can enter while this current reader is inside the critical section


        printf("[Reader %ld] Reading... shared_data is %d\n", id, shared_data);
        sleep(1);

        queue_wait(&mutex);
        readcnt--;
        if (readcnt == 0) { // No reader is left in the critical section
            queue_signal(&wrt); // Writers can write (shared_data)
        }
        queue_signal(&mutex); // Reader leaves

        sleep(1);
    }
    return NULL;
}

int main() {
    // Initialize semaphores as binary semaphores (initialized to 1)
    queue_sem_init(&mutex, 1);
    queue_sem_init(&wrt, 1);

    pthread_t readers[10], writers[5];

    printf("Starting Reader-Writer simulation...\n\n");

    // Create 5 writers and 10 readers
    for (long i = 0; i < 5; i++) {
        pthread_create(&writers[i], NULL, writer, (void*)(i + 1));
    }
    for (long i = 0; i < 10; i++) {
        pthread_create(&readers[i], NULL, reader, (void*)(i + 1));
    }

    // Wait for all threads to finish
    for (int i = 0; i < 5; i++) {
        pthread_join(writers[i], NULL);
    }
    for (int i = 0; i < 10; i++) {
        pthread_join(readers[i], NULL);
    }

    printf("\nSimulation complete. Final shared_data = %d\n", shared_data);
    return 0;
}
