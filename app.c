#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include "app.h"
#include "buffer.h"
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <string.h>

#define LOG_DIR "./logs/"
#define LOG_FILE_SIZE 256
#define ALL_APPS_LOG "all_apps_log.txt"

struct temp_buffer* shared_temp_buffers;  // Extern to access shared memory
static int app_id;  // Application ID assigned to this process
static struct temp_buffer* my_temp_buffer;  // Pointer to this app's temp buffer
static int should_exit = 0;  // Flag to control thread exit



//Function to log messages to individual and combined log files
void log_to_file(int app_id, const char* message) {
    char log_file[LOG_FILE_SIZE];
    snprintf(log_file, sizeof(log_file), LOG_DIR "app%d_log.txt", app_id);

     //Open the application log file
    FILE *file = fopen(log_file, "a");
    if (file) {
        fprintf(file, "%s\n", message);
        fclose(file);
    } else {
        perror("Failed to open application log file");
    }

     //Log to the combined log file
    file = fopen(ALL_APPS_LOG, "a");
    if (file) {
        fprintf(file, "App %d: %s\n", app_id, message);
        fclose(file);
    } else {
        perror("Failed to open combined log file");
    }
}



// Function to check and process messages from the temp buffer
void* check_temp_buffer(void* arg) {
    printf("App %d: check_temp_buffer started\n", app_id + 1);

    while (!should_exit) {
        pthread_mutex_lock(&my_temp_buffer->mutex);
        if (my_temp_buffer->count > 0) {
            struct buffer_item item = my_temp_buffer->items[--my_temp_buffer->count];
            printf("App %d: Processing message: %s\n", app_id + 1, item.data);

            // Log processing message
            char log_message[256];
            snprintf(log_message, sizeof(log_message), "Processed message: %s", item.data);
            log_to_file(app_id + 1, log_message);
        }
        pthread_mutex_unlock(&my_temp_buffer->mutex);

        sleep(3);  // Check every 3 seconds
    }

    return NULL;
}



// Function to run the application
void run_application(int id, struct temp_buffer* temp_buffers) {
    app_id = id - 1;  // Adjust for 0-based indexing
    my_temp_buffer = &temp_buffers[app_id];  // Assign this process's temp buffer

    printf("Application %d started, temp buffer address: %p\n", app_id + 1, (void*)my_temp_buffer);

    // Create a thread to check the temp buffer for messages
    pthread_t temp_buffer_thread;
    pthread_create(&temp_buffer_thread, NULL, check_temp_buffer, NULL);

    // Wait for the thread to finish
    pthread_join(temp_buffer_thread, NULL);

    // Perform any necessary cleanup
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <app_id>\n", argv[0]);
        exit(1);
    }

    int app_id = atoi(argv[1]);  // Convert the app_id argument to integer
    printf("App started with app_id: %d\n", app_id);

    // Attach to the shared memory segment created in main.c
    int shm_fd = shm_open("/temp_buffers", O_RDWR, 0666);  // Open the shared memory region
    if (shm_fd == -1) {
        perror("shm_open");
        exit(1);
    }

    shared_temp_buffers = mmap(0, NUM_APPS * sizeof(struct temp_buffer),
        PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shared_temp_buffers == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }

    // Run the application logic for this app_id
    run_application(app_id, shared_temp_buffers);

    return 0;
}

