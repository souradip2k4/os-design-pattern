#ifndef QUEUE_SEM_H
#define QUEUE_SEM_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <linux/futex.h>
#include <stdint.h>

/**
 * Represents a thread waiting in the semaphore queue.
 */
typedef struct wait_node {
    atomic_int is_blocked; // Changed to atomic_int because futex requires 32-bit integers (1 = blocked, 0 = awake)
    struct wait_node *next;
} wait_node_t;

/**
 * A custom semaphore with running and waiting queues.
 * Built from scratch without OS conditional variables.
 */
typedef struct {
    int value;               // The semaphore count. Negative means threads are waiting.
    atomic_flag lock;        // A tiny spinlock just to protect the queue from race conditions
    wait_node_t *head;       // Front of the waiting queue
    wait_node_t *tail;       // End of the waiting queue
} queue_sem_t;

/**
 * Initializes the queue-based semaphore.
 */
static inline void queue_sem_init(queue_sem_t *sem, int init_val) {
    sem->value = init_val;
    atomic_flag_clear(&sem->lock);
    sem->head = NULL;
    sem->tail = NULL;
}

/**
 * Internal helper to lock the semaphore's queue structure.
 */
static inline void sem_lock(queue_sem_t *sem) {
    int i = 1;
    while (atomic_flag_test_and_set(&sem->lock)) {
        // Spin until we successfully grab the structural lock
        printf("!!! CPU cycles wasted %d times !!!\n", i++);
    }
}

/**
 * Internal helper to unlock the semaphore's queue structure.
 */
static inline void sem_unlock(queue_sem_t *sem) {
    atomic_flag_clear(&sem->lock);
}

/**
 * Wait (P / down) operation.
 * If unavailable, adds the thread to the waiting queue and blocks.
 */
static inline void queue_wait(queue_sem_t *sem) {
    // We can make sem->value and atomicint but still we will need this sem_lock() and sem_unlock() to lock the critcal section dealing with linked list
    sem_lock(sem);

    sem->value--; // Decrement the count

    if (sem->value >= 0) {
        // The resource is available, we can enter the critical section immediately.
        sem_unlock(sem);
        return;
    }

    // The resource is NOT available. We must join the waiting queue.

    // Create a node for this thread on the local stack
    wait_node_t node;
    atomic_init(&node.is_blocked, 1);
    node.next = NULL;

    // Add the node to the tail of the FIFO queue
    if (sem->tail == NULL) {
        sem->head = &node;
        sem->tail = &node;
    } else {
        sem->tail->next = &node;
        sem->tail = &node;
    }

    // Release the structural lock BEFORE we block, so others can use the semaphore
    sem_unlock(sem);

    // ---------------------------------------------------------
    // THE THREAD BLOCKS HERE (No wasted CPU!)
    // We now use the Linux 'futex' system call to tell the OS scheduler
    // to put this thread completely to sleep until 'is_blocked' is no longer 1.
    //
    // *Note: Even system libraries use a small while loop around the sleep call
    // to protect against "spurious wakeups" (the OS occasionally waking the
    // thread by accident), but it will NOT waste CPU cycles spinning!
    // ---------------------------------------------------------
    int i = 1;
    while (atomic_load(&node.is_blocked) == 1) {
        printf("!!! CPU cycles wasted %d times !!!\n", i++);
        syscall(SYS_futex, (uint32_t*)&node.is_blocked, FUTEX_WAIT_PRIVATE, 1, NULL, NULL, 0);
    }
}

/**
 * Signal (V / up) operation.
 * Releases the resource and wakes up the first thread in the waiting queue.
 */
static inline void queue_signal(queue_sem_t *sem) {
    // We can make sem->value and atomicint but still we will need this sem_lock() and sem_unlock() to lock the critcal section dealing with linked list
    sem_lock(sem);

    sem->value++; // Increment the count

    if (sem->value <= 0) {
        // There are threads waiting in the queue! We need to wake the first one up.
        if (sem->head != NULL) {
            wait_node_t *node_to_wake = sem->head;

            // Remove it from the queue
            sem->head = node_to_wake->next;
            if (sem->head == NULL) {
                sem->tail = NULL;
            }

            // "Wake up" the thread by setting its blocked flag to 0
            atomic_store(&node_to_wake->is_blocked, 0);

            // Tell the Linux kernel to wake up the specific sleeping thread!
            syscall(SYS_futex, (uint32_t*)&node_to_wake->is_blocked, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0);
        }
    }

    sem_unlock(sem);
}

#endif // QUEUE_SEM_H
