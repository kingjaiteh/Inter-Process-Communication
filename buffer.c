#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include "buffer.h"

struct circular_buffer main_buffer;  // Global circular buffer
bool should_stop = false;  // Flag to signal the producer and consumer to stop

void buffer_init(struct temp_buffer* temp_buffers) {
    // Initialize the circular buffer
    main_buffer.read = 0;
    main_buffer.write = 0;
    main_buffer.count = 0;

    // Initialize semaphores for synchronization
    sem_init(&main_buffer.mutex, 0, 1);  // Binary semaphore for mutual exclusion
    sem_init(&main_buffer.empty, 0, BUFFER_SIZE);  // Empty slots available in the buffer
    sem_init(&main_buffer.full, 0, 0);  // Full slots in the buffer

    // Initialize mutexes for temporary buffers
    for (int i = 0; i < NUM_APPS; i++) {
        temp_buffers[i].count = 0;
        pthread_mutex_init(&temp_buffers[i].mutex, NULL);
    }
}

void buffer_cleanup(struct temp_buffer* temp_buffers) {
    // Destroy semaphores
    sem_destroy(&main_buffer.mutex);
    sem_destroy(&main_buffer.empty);
    sem_destroy(&main_buffer.full);

    // Destroy mutexes for temporary buffers
    for (int i = 0; i < NUM_APPS; i++) {
        pthread_mutex_destroy(&temp_buffers[i].mutex);
    }
}

void bubbleSortHelper(int arr[], int n) {
    int i, j, temp;
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                // Swap elements
                temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

void simulate_bubble_sort_work() {
    // Simulate work with random array size
    int n = rand() % 300 + 1;  // Random size between 1 and 300
    int arr[n];

    // Fill the array with random values
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 100;
    }

    // Perform the bubble sort
    bubbleSortHelper(arr, n);
}

void* producer_function(void* arg) {
    struct temp_buffer* temp_buffers = (struct temp_buffer*)arg;
    FILE* input_file = fopen("input.txt", "r");
    if (!input_file) {
        perror("Failed to open input file");
        return NULL;
    }

    char line[MAX_DATA_LEN];
    struct buffer_item item;
    int line_num = 0;

    // Read each line from input.txt
    while (fgets(line, sizeof(line), input_file)) {
        // Parse the line to extract message information
        sscanf(line, "app%d %d %d %[^\n]", &item.app_id, &item.priority,
            &item.random_time_interval, item.data);
        item.timestamp = time(NULL);  // Add timestamp to the item

        // Simulate processing with bubble sort
        simulate_bubble_sort_work();

        // Wait for an empty slot, lock the buffer
        sem_wait(&main_buffer.empty);
        sem_wait(&main_buffer.mutex);

        // Write the item to the circular buffer
        main_buffer.items[main_buffer.write] = item;
        main_buffer.write = (main_buffer.write + 1) % BUFFER_SIZE;
        main_buffer.count++;

        // Log the producer activity
        printf("Producer: Added message (line %d) app_id=%d priority=%d\n",
            ++line_num, item.app_id, item.priority);

        // Release the lock and signal that there's a new item
        sem_post(&main_buffer.mutex);
        sem_post(&main_buffer.full);

        // Check if we should stop
        if (should_stop) break;
    }

    fclose(input_file);
    return NULL;
}

void* consumer_function(void* arg) {
    struct temp_buffer* temp_buffers = (struct temp_buffer*)arg;
    struct buffer_item item;

    while (!should_stop) {
        // Wait for a full slot, lock the buffer
        sem_wait(&main_buffer.full);
        sem_wait(&main_buffer.mutex);

        // Read from the circular buffer
        item = main_buffer.items[main_buffer.read];
        main_buffer.read = (main_buffer.read + 1) % BUFFER_SIZE;
        main_buffer.count--;

        // Release the lock and signal that there's an empty slot
        sem_post(&main_buffer.mutex);
        sem_post(&main_buffer.empty);

        // Place the item into the appropriate temporary buffer based on app_id
        pthread_mutex_lock(&temp_buffers[item.app_id - 1].mutex);
        temp_buffers[item.app_id - 1].items[temp_buffers[item.app_id - 1].count++] = item;
        pthread_mutex_unlock(&temp_buffers[item.app_id - 1].mutex);

        // Log the consumer activity
        printf("Consumer: Processed message app_id=%d priority=%d\n",
            item.app_id, item.priority);
    }

    return NULL;
}

