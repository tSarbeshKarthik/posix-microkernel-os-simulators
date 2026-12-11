#include <stdio.h>
#include <stdbool.h>

int np, nr;
int alloc[10][10], max_mat[10][10], need[10][10], avail[10];

void calculateNeed() {
    for (int i = 0; i < np; i++) {
        for (int j = 0; j < nr; j++) {
            need[i][j] = max_mat[i][j] - alloc[i][j];
        }
    }
}

bool isSafe(int safeSeq[]) {
    int work[10];
    bool finish[10] = {false};

    for (int i = 0; i < nr; i++) work[i] = avail[i];

    int count = 0;
    while (count < np) {
        bool found = false;
        for (int i = 0; i < np; i++) {
            if (!finish[i]) {
                bool possible = true;
                for (int j = 0; j < nr; j++) {
                    if (need[i][j] > work[j]) {
                        possible = false;
                        break;
                    }
                }
                if (possible) {
                    for (int j = 0; j < nr; j++) work[j] += alloc[i][j];
                    safeSeq[count++] = i;
                    finish[i] = true;
                    found = true;
                }
            }
        }
        if (!found) return false;
    }
    return true;
}

void printData() {
    printf("\nPid\tAlloc\tMax\tNeed\tAvailable\n");
    for (int i = 0; i < np; i++) {
        printf("P%d\t", i);
        for (int j = 0; j < nr; j++) printf("%d ", alloc[i][j]);
        printf("\t");
        for (int j = 0; j < nr; j++) printf("%d ", max_mat[i][j]);
        printf("\t");
        for (int j = 0; j < nr; j++) printf("%d ", need[i][j]);
        printf("\t");
        if (i == 0) {
            for (int j = 0; j < nr; j++) printf("%d ", avail[j]);
        }
        printf("\n");
    }
}

void resourceRequest() {
    int p, req[10];
    printf("Enter process requesting resources (0 to %d): ", np - 1);
    scanf("%d", &p);
    printf("Enter request vector: ");
    for (int i = 0; i < nr; i++) scanf("%d", &req[i]);

    for (int i = 0; i < nr; i++) {
        if (req[i] > need[p][i]) {
            printf("Error: Process exceeded maximum claim.\n");
            return;
        }
        if (req[i] > avail[i]) {
            printf("Process P%d must wait. Resources unavailable.\n", p);
            return;
        }
    }

    for (int i = 0; i < nr; i++) {
        avail[i] -= req[i];
        alloc[p][i] += req[i];
        need[p][i] -= req[i];
    }

    int safeSeq[10];
    if (isSafe(safeSeq)) {
        printf("Request granted successfully.\n");
    } else {
        printf("Request denied: Grants lead to an unsafe state. Rolling back.\n");
        for (int i = 0; i < nr; i++) {
            avail[i] += req[i];
            alloc[p][i] -= req[i];
            need[p][i] += req[i];
        }
    }
}

int main() {
    int choice, safeSeq[10];

    while (1) {
        printf("\n--- Banker's Algorithm ---\n");
        printf("1. Read Data\n2. Print Data\n3. Resource Request\n4. Print Safety Sequence\n5. Exit\n");
        printf("Enter option: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                printf("Enter number of processes: ");
                scanf("%d", &np);
                printf("Enter number of resources: ");
                scanf("%d", &nr);

                printf("Enter Available instances of resources: ");
                for (int i = 0; i < nr; i++) scanf("%d", &avail[i]);

                printf("Enter Maximum Requirement matrix (%dx%d):\n", np, nr);
                for (int i = 0; i < np; i++)
                    for (int j = 0; j < nr; j++)
                        scanf("%d", &max_mat[i][j]);

                printf("Enter Allocated instances matrix (%dx%d):\n", np, nr);
                for (int i = 0; i < np; i++)
                    for (int j = 0; j < nr; j++)
                        scanf("%d", &alloc[i][j]);

                calculateNeed();
                break;

            case 2:
                printData();
                break;

            case 3:
                resourceRequest();
                break;

            case 4:
                if (isSafe(safeSeq)) {
                    printf("System is in a SAFE state.\nSafety Sequence: ");
                    for (int i = 0; i < np; i++) printf("P%d ", safeSeq[i]);
                    printf("\n");
                } else {
                    printf("System is in an UNSAFE state!\n");
                }
                break;

            case 5:
                return 0;

            default:
                printf("Invalid option!\n");
        }
    }
}
