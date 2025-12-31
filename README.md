README: InterProcess Communication (IPC) Project
Overview of System Architecture

This project implements a multi-threaded producer-consumer model using shared memory to facilitate interprocess communication. The architecture consists of:

    Main Program:
        Initializes shared memory for a temporary buffer used by the producer and consumer threads.
        Creates multiple application processes that operate independently to simulate various tasks.

    Producer Thread:
        Generates messages and adds them to the shared temporary buffer.
        Uses semaphores to signal when new messages are available for consumption.

    Consumer Thread:
        Retrieves messages from the shared temporary buffer and processes them.
        Implements logging functionality for individual and combined log files.

    Application Processes:
        Each application has its own thread that checks for messages in the temporary buffer.
        Processes messages by logging them and performing simulated tasks.

    Synchronization:
        Utilizes mutexes and semaphores to manage access to shared resources and coordinate message processing.

Key Design Decisions

    Shared Memory Usage:
        Implemented shared memory to allow multiple processes to access a common buffer efficiently, minimizing overhead associated with file I/O operations.

    Threaded Architecture:
        Designed the producer and consumer as threads within the main process, which simplifies the management of shared resources and improves responsiveness.

    Logging Mechanism:
        Developed a logging system that tracks messages in both individual application logs and a combined log file to maintain comprehensive records of operations.

    Exit Condition Handling:
        Added an exit conditions for threads to ensure a clean termination of processes and proper resource deallocation.

Synchronization Mechanisms Used

    Mutexes:
        Used to ensure mutual exclusion when accessing the shared temporary buffer. This prevents data races and ensures that only one thread can modify the buffer at a time.

    Semaphores:
        Implemented semaphores to signal the producer when new messages are available and to control the consumption of messages by the consumer thread.


Challenges Faced and How They Were Overcome

    Race Conditions:
        Initially encountered race conditions due to multiple threads accessing the shared buffer. This was mitigated by implementing mutexes to synchronize access and ensure that only one thread modifies the buffer at a time.

    Segmentation Faults:
        Experienced segmentation faults when accessing uninitialized or improperly managed pointers. Added checks for null pointers and ensured proper cleanup of resources before exiting threads.

    Logging Issues:
        Faced challenges with concurrent logging from multiple threads. This was resolved by opening log files with each thread while ensuring logs were flushed to maintain data integrity.

    Thread Termination:
        Struggled with ensuring threads terminated after processing all messages. Introduced conditions to check for message availability and to signal threads to exit when processing was complete.

Performance Analysis and Potential Areas for Improvement

    Performance:
        The system exhibits satisfactory performance in terms of message processing speed and responsiveness, with messages processed at intervals of three seconds. The use of shared memory significantly reduces latency compared to file-based communication.

    Areas for Improvement:
        More work needed to handle exiting the program
        Error Handling: Enhance error handling throughout the system to provide more informative feedback and prevent crashes under abnormal conditions.
