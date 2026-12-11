#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MSG_SIZE 64
#define LOG_FILE "microkernel_log.txt"

// Utility function to print logs to terminal and append to log file
void log_event(const char *message) {
    printf("%s\n", message);
    FILE *fp = fopen(LOG_FILE, "a");
    if (fp != NULL) {
        fprintf(fp, "%s\n", message);
        fclose(fp);
    }
}

// Subsystem 1: Process Manager
void process_manager_subsystem(int read_fd) {
    char command[MSG_SIZE];
    read(read_fd, command, sizeof(command));
    if (strcmp(command, "create_process") == 0) {
        log_event("[Process Manager] Scheduler starting 3 processes...");
        for (int i = 1; i <= 3; i++) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[Process Manager] Process %d running and completed.", i);
            log_event(buf);
            usleep(50000);
        }
    }
    close(read_fd);
    exit(0);
}

// Subsystem 2: File System
void file_system_subsystem(int read_fd) {
    char command[MSG_SIZE];
    read(read_fd, command, sizeof(command));
    if (strcmp(command, "read_file") == 0) {
        log_event("[File System] Reading file: test.txt");
        FILE *fp = fopen("test.txt", "r");
        if (fp == NULL) {
            log_event("[File System] Error: test.txt not found!");
        } else {
            char buffer[256];
            if (fgets(buffer, sizeof(buffer), fp) != NULL) {
                buffer[strcspn(buffer, "\r\n")] = 0; // Strip newline
                char log_buf[300];
                snprintf(log_buf, sizeof(log_buf), "[File System] Content: \"%s\"", buffer);
                log_event(log_buf);
            }
            fclose(fp);
        }
    }
    close(read_fd);
    exit(0);
}

// Subsystem 3: Device Driver (Interactive Input)
void device_driver_subsystem(int read_fd) {
    char command[MSG_SIZE];
    read(read_fd, command, sizeof(command));
    if (strcmp(command, "device_input") == 0) {
        char user_input[128];
        char log_buf[256];
        log_event("[Device Driver] Keyboard driver initialized.");
        printf("[Device Driver] Enter keyboard input: ");
        fflush(stdout); // Flush buffer before reading input
        if (fgets(user_input, sizeof(user_input), stdin) != NULL) {
            user_input[strcspn(user_input, "\r\n")] = 0; // Strip trailing newline
            snprintf(log_buf, sizeof(log_buf), "[Device Driver] User typed: %s", user_input);
            log_event(log_buf);
        }
    }
    close(read_fd);
    exit(0);
}

int main() {
    int choice;

    // Reset log file at startup
    FILE *fp = fopen(LOG_FILE, "w");
    if (fp) {
        fprintf(fp, "=== MICROKERNEL SYSTEM LOG START ===\n");
        fclose(fp);
    }
    log_event("[Microkernel] System initialized. Interactive kernel ready.");

    while (1) {
        printf("\n====================================\n");
        printf("      MICROKERNEL SUBSYSTEM MENU    \n");
        printf("====================================\n");
        printf("1. Execute Process Manager Subsystem\n");
        printf("2. Execute File System Subsystem\n");
        printf("3. Execute Device Driver Subsystem\n");
        printf("4. Shutdown Microkernel\n");
        printf("Enter your choice (1-4): ");

        if (scanf("%d", &choice) != 1) break;

        // Clear stdin buffer after scanf to avoid input leakage into subsystem
        int c;
        while ((c = getchar()) != '\n' && c != EOF);

        if (choice == 4) {
            log_event("[Microkernel] Shutting down microkernel services.");
            break;
        }

        int pipe_fd[2];
        if (pipe(pipe_fd) < 0) {
            perror("Pipe creation failed");
            continue;
        }

        pid_t pid = fork();
        if (pid == 0) {
            // --- Child Subsystem Process ---
            close(pipe_fd[1]); // Close write end
            if (choice == 1) process_manager_subsystem(pipe_fd[0]);
            else if (choice == 2) file_system_subsystem(pipe_fd[0]);
            else if (choice == 3) device_driver_subsystem(pipe_fd[0]);
            exit(0);
        } else {
            // --- Parent Microkernel Process ---
            close(pipe_fd[0]); // Close read end
            if (choice == 1) {
                log_event("\n[Microkernel] Sending IPC command 'create_process' to Process Manager...");
                write(pipe_fd[1], "create_process", strlen("create_process") + 1);
            } else if (choice == 2) {
                log_event("\n[Microkernel] Sending IPC command 'read_file' to File System...");
                write(pipe_fd[1], "read_file", strlen("read_file") + 1);
            } else if (choice == 3) {
                log_event("\n[Microkernel] Sending IPC command 'device_input' to Device Driver...");
                write(pipe_fd[1], "device_input", strlen("device_input") + 1);
            } else {
                printf("Invalid selection!\n");
                close(pipe_fd[1]);
                wait(NULL);
                continue;
            }
            close(pipe_fd[1]);
            waitpid(pid, NULL, 0); // Synchronize execution sequence
            log_event("[Microkernel] Subsystem execution finished.");
        }
    }
    return 0;
}
