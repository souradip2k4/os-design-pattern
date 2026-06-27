#ifndef SPINLOCK_SEM_H
#define SPINLOCK_SEM_H

#include <stdatomic.h>

// A simple semaphore structure using busy-waiting.
typedef struct {
    atomic_int value;
} spinlock_sem_t;

/**
 * Initializes the spinlock semaphore.
 */
static inline void sl_sem_init(spinlock_sem_t *sem, int init_val) {
    atomic_init(&sem->value, init_val);
}

/**
 * Wait (P / down) operation.
 * Uses a normal while loop for busy-waiting (spinlock style).
 */
static inline void sl_wait(spinlock_sem_t *sem) {
    int expected;
    while (1) {
        // Read the current value
        expected = atomic_load(&sem->value);

        // If the semaphore is available (value > 0), attempt to acquire it
        if (expected > 0) {
            if (atomic_compare_exchange_weak(&sem->value, &expected, expected - 1)) {
                break;
            }
        }
        // Otherwise, it just spins in the while loop (busy-wait)
    }
}

/**
 * Post (V / up) operation.
 * Releases the semaphore by incrementing the value.
 */
static inline void sl_signal(spinlock_sem_t *sem) {
    // Atomically increment the value to release the resource
    atomic_fetch_add(&sem->value, 1);
}

#endif // SPINLOCK_SEM_H
