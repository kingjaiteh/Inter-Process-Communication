#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/wait.h>
#include "buffer.h"
#include "app.h"

// Shared temporary buffers
struct temp_buffer* shared_temp_buffers;

void create_application_process(int app_id) {
    pid_t pid = fork();
    if (pid == 0) { // Child process
        char app_id_str[3];
        snprintf(app_id_str, sizeof(app_id_str), "%d", app_id);

        // Execute the app process and pass the application ID
        execl("./app", "app", app_id_str, NULL);  // Ensure the executable is named 'app'
        perror("execl failed");
        exit(1);
    }
}

int main() {
    printf("Main program started\n");

    // Optional: Create logs directory if it doesn't exist
    system("mkdir -p logs");

    int shm_fd; // Declare shm_fd for shared memory
    pthread_t producer, consumer; // Declare producer and consumer threads

    // Step 1: Create shared memory for temp buffers
    shm_fd = shm_open("/temp_buffers", O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open failed");
        exit(1);
    }

    // Set the size of shared memory for NUM_APPS temp buffers
    if (ftruncate(shm_fd, NUM_APPS * sizeof(struct temp_buffer)) == -1) {
        perror("ftruncate failed");
        exit(1);
    }

    // Map the shared memory
    shared_temp_buffers = mmap(0, NUM_APPS * sizeof(struct temp_buffer),
        PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shared_temp_buffers == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }

    // Step 2: Initialize the circular buffer and temp buffers
    buffer_init(shared_temp_buffers);
    printf("Buffer initialized\n");

    // Step 3: Create application processes (one for each app)
    for (int i = 1; i <= NUM_APPS; i++) {
        create_application_process(i);
    }

    // Step 4: Create producer and consumer threads
    printf("Creating producer thread\n");
    if (pthread_create(&producer, NULL, producer_function, shared_temp_buffers) != 0) {
        perror("Failed to create producer thread");
        exit(1);
    }

    printf("Creating consumer thread\n");
    if (pthread_create(&consumer, NULL, consumer_function, shared_temp_buffers) != 0) {
        perror("Failed to create consumer thread");
        exit(1);
    }

    // Step 5: Wait for all child processes to finish
    for (int i = 0; i < NUM_APPS; i++) {
        int status;
        wait(&status);
        printf("Child process %d exited with status %d\n", i + 1, WEXITSTATUS(status));
    }

    // Step 6: Signal threads to stop
    printf("All child processes finished, signaling threads to stop\n");
    should_stop = true;

    // Post to semaphores to unblock threads
    sem_post(&main_buffer.full);
    sem_post(&main_buffer.empty);

    // Step 7: Wait for producer and consumer threads to finish
    printf("Waiting for producer thread to finish\n");
    pthread_join(producer, NULL);
    printf("Producer thread finished\n");

    printf("Waiting for consumer thread to finish\n");
    pthread_join(consumer, NULL);
    printf("Consumer thread finished\n");

    // Step 8: Cleanup
    buffer_cleanup(shared_temp_buffers);

    // Unmap and clean up shared memory
    munmap(shared_temp_buffers, NUM_APPS * sizeof(struct temp_buffer));
    close(shm_fd);
    shm_unlink("/temp_buffers");

    printf("Main program finished\n");
    return 0;
}

