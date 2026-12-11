#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define MAX_PROCESSES 100

typedef struct {
    char pid[10];
    int arrival_time;
    int burst_time;
    int priority;

    // Computed values
    int remaining_time;
    int completion_time;
    int turnaround_time;
    int waiting_time;
    bool is_completed;
} Process;

// Keeps track of process runs for rendering the Gantt chart
typedef struct {
    char pid[10];
    int start_time;
    int end_time;
} GanttBlock;

// Function prototypes
void read_input(Process proc[], int *n, bool need_priority);
void print_results_and_gantt(Process proc[], int n, GanttBlock gantt[], int gantt_count);
void fcfs_scheduling(Process proc[], int n);
void non_preemptive_priority(Process proc[], int n);
void preemptive_priority(Process proc[], int n);

int main() {
    int choice;
    char cont;

    do {
        printf("\n==========================================");
        printf("\n           CPU SCHEDULING ALGORITHMS        ");
        printf("\n==========================================");
        printf("\n1. First-Come, First-Served (FCFS)");
        printf("\n2. Non-Preemptive Priority");
        printf("\n3. Preemptive Priority");
        printf("\n4. EXIT");
        printf("\n------------------------------------------");
        printf("\nEnter your option: ");
        scanf("%d", &choice);

        Process proc[MAX_PROCESSES];
        int n;

        switch (choice) {
            case 1:
                printf("\n--- Policy 1: FCFS CPU SCHEDULER ---\n");
                read_input(proc, &n, false);
                fcfs_scheduling(proc, n);
                break;

            case 2:
                printf("\n--- Policy 2: Non-Preemptive Priority SCHEDULER ---\n");
                printf("(Note: Lower number indicates higher priority)\n");
                read_input(proc, &n, true);
                non_preemptive_priority(proc, n);
                break;

            case 3:
                printf("\n--- Policy 3: Preemptive Priority SCHEDULER ---\n");
                printf("(Note: Lower number indicates higher priority)\n");
                read_input(proc, &n, true);
                preemptive_priority(proc, n);
                break;

            case 4:
                printf("\nExiting program. Goodbye!\n");
                exit(0);

            default:
                printf("\nInvalid option! Please try again.\n");
                continue;
        }

        printf("\nWant to Continue (Y/N): ");
        scanf(" %c", &cont);

    } while (cont == 'Y' || cont == 'y');

    return 0;
}

// Reads process input details from the user
void read_input(Process proc[], int *n, bool need_priority) {
    printf("Number of Processes: ");
    scanf("%d", n);

    for (int i = 0; i < *n; i++) {
        printf("\nProcess ID: ");
        scanf("%s", proc[i].pid);
        printf("Arrival Time: ");
        scanf("%d", &proc[i].arrival_time);
        printf("Burst Time: ");
        scanf("%d", &proc[i].burst_time);

        if (need_priority) {
            printf("Priority: ");
            scanf("%d", &proc[i].priority);
        } else {
            proc[i].priority = 0;
        }

        // Initialize state fields
        proc[i].remaining_time = proc[i].burst_time;
        proc[i].is_completed = false;
    }
}

// Calculates metrics, prints summary table, and draws the ASCII Gantt Chart
void print_results_and_gantt(Process proc[], int n, GanttBlock gantt[], int gantt_count) {
    float total_tat = 0, total_wt = 0;

    printf("\n=========================================================================\n");
    printf("%-12s | %-12s | %-10s | %-15s | %-12s\n",
           "Process ID", "Arrival Time", "Burst Time", "Turnaround Time", "Waiting Time");
    printf("-------------------------------------------------------------------------\n");

    for (int i = 0; i < n; i++) {
        proc[i].turnaround_time = proc[i].completion_time - proc[i].arrival_time;
        proc[i].waiting_time = proc[i].turnaround_time - proc[i].burst_time;

        total_tat += proc[i].turnaround_time;
        total_wt += proc[i].waiting_time;

        printf("%-12s | %-12d | %-10d | %-15d | %-12d\n",
               proc[i].pid, proc[i].arrival_time, proc[i].burst_time,
               proc[i].turnaround_time, proc[i].waiting_time);
    }

    printf("=========================================================================\n");
    printf("%-39s | %-15.2f | %-12.2f\n", "Average", total_tat / n, total_wt / n);
    printf("=========================================================================\n");

    // Print Gantt Chart
    printf("\n--- GANTT CHART ---\n\n ");

    // Top border
    for (int i = 0; i < gantt_count; i++) {
        printf("-------");
    }
    printf("\n|");

    // Process blocks
    for (int i = 0; i < gantt_count; i++) {
        printf(" %-3s |", gantt[i].pid);
    }
    printf("\n ");

    // Bottom border
    for (int i = 0; i < gantt_count; i++) {
        printf("-------");
    }
    printf("\n");

    // Timeline numbers
    printf("%d", gantt[0].start_time);
    for (int i = 0; i < gantt_count; i++) {
        printf("%*d", 7, gantt[i].end_time);
    }
    printf("\n\n");
}

// 1. First-Come, First-Served (FCFS) Scheduling
void fcfs_scheduling(Process proc[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (proc[j].arrival_time > proc[j + 1].arrival_time) {
                Process temp = proc[j];
                proc[j] = proc[j + 1];
                proc[j + 1] = temp;
            }
        }
    }

    GanttBlock gantt[MAX_PROCESSES];
    int gantt_count = 0;
    int current_time = 0;

    for (int i = 0; i < n; i++) {
        if (current_time < proc[i].arrival_time) {
            gantt[gantt_count].start_time = current_time;
            gantt[gantt_count].end_time = proc[i].arrival_time;
            snprintf(gantt[gantt_count].pid, sizeof(gantt[gantt_count].pid), "IDLE");
            gantt_count++;
            current_time = proc[i].arrival_time;
        }

        gantt[gantt_count].start_time = current_time;
        current_time += proc[i].burst_time;
        gantt[gantt_count].end_time = current_time;
        snprintf(gantt[gantt_count].pid, sizeof(gantt[gantt_count].pid), "%s", proc[i].pid);
        gantt_count++;

        proc[i].completion_time = current_time;
    }

    print_results_and_gantt(proc, n, gantt, gantt_count);
}

// 2. Non-Preemptive Priority Scheduling
void non_preemptive_priority(Process proc[], int n) {
    GanttBlock gantt[MAX_PROCESSES];
    int gantt_count = 0;
    int current_time = 0;
    int completed = 0;

    while (completed < n) {
        int best_idx = -1;
        int highest_priority = 1e9;

        for (int i = 0; i < n; i++) {
            if (proc[i].arrival_time <= current_time && !proc[i].is_completed) {
                if (proc[i].priority < highest_priority) {
                    highest_priority = proc[i].priority;
                    best_idx = i;
                } else if (proc[i].priority == highest_priority) {
                    if (proc[i].arrival_time < proc[best_idx].arrival_time) {
                        best_idx = i;
                    }
                }
            }
        }

        if (best_idx != -1) {
            gantt[gantt_count].start_time = current_time;
            current_time += proc[best_idx].burst_time;
            gantt[gantt_count].end_time = current_time;
            snprintf(gantt[gantt_count].pid, sizeof(gantt[gantt_count].pid), "%s", proc[best_idx].pid);
            gantt_count++;

            proc[best_idx].completion_time = current_time;
            proc[best_idx].is_completed = true;
            completed++;
        } else {
            int next_arrival = 1e9;
            for (int i = 0; i < n; i++) {
                if (!proc[i].is_completed && proc[i].arrival_time < next_arrival) {
                    next_arrival = proc[i].arrival_time;
                }
            }

            gantt[gantt_count].start_time = current_time;
            current_time = next_arrival;
            gantt[gantt_count].end_time = current_time;
            snprintf(gantt[gantt_count].pid, sizeof(gantt[gantt_count].pid), "IDLE");
            gantt_count++;
        }
    }

    print_results_and_gantt(proc, n, gantt, gantt_count);
}

// 3. Preemptive Priority Scheduling
void preemptive_priority(Process proc[], int n) {
    GanttBlock gantt[MAX_PROCESSES * 10];
    int gantt_count = 0;
    int current_time = 0;
    int completed = 0;

    char last_running_pid[10] = "";

    while (completed < n) {
        int best_idx = -1;
        int highest_priority = 1e9;

        for (int i = 0; i < n; i++) {
            if (proc[i].arrival_time <= current_time && proc[i].remaining_time > 0) {
                if (proc[i].priority < highest_priority) {
                    highest_priority = proc[i].priority;
                    best_idx = i;
                } else if (proc[i].priority == highest_priority) {
                    if (proc[i].arrival_time < proc[best_idx].arrival_time) {
                        best_idx = i;
                    }
                }
            }
        }

        if (best_idx != -1) {
            if (gantt_count == 0 || strcmp(last_running_pid, proc[best_idx].pid) != 0) {
                gantt[gantt_count].start_time = current_time;
                snprintf(gantt[gantt_count].pid, sizeof(gantt[gantt_count].pid), "%s", proc[best_idx].pid);
                snprintf(last_running_pid, sizeof(last_running_pid), "%s", proc[best_idx].pid);
                gantt_count++;
            }

            proc[best_idx].remaining_time--;
            current_time++;
            gantt[gantt_count - 1].end_time = current_time;

            if (proc[best_idx].remaining_time == 0) {
                proc[best_idx].completion_time = current_time;
                proc[best_idx].is_completed = true;
                completed++;
            }
        } else {
            if (gantt_count == 0 || strcmp(last_running_pid, "IDLE") != 0) {
                gantt[gantt_count].start_time = current_time;
                snprintf(gantt[gantt_count].pid, sizeof(gantt[gantt_count].pid), "IDLE");
                snprintf(last_running_pid, sizeof(last_running_pid), "IDLE");
                gantt_count++;
            }

            current_time++;
            gantt[gantt_count - 1].end_time = current_time;
        }
    }

    print_results_and_gantt(proc, n, gantt, gantt_count);
}
