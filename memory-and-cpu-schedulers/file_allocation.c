/*
 * File Allocation Techniques
 * Main memory is simulated as a linked list of disk blocks.
 * Implements Contiguous, Linked and Indexed allocation.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_FILES 50
#define MAX_NAME 30

typedef struct Block {
    int id;
    int free;                 // 1 = free, 0 = allocated
    char filename[MAX_NAME];  // owner file, empty string if free
    int nextFileBlock;        // id of next block of the SAME file (Linked Allocation only), -1 if none
    struct Block *nextMem;    // link to the next memory block
} Block;

typedef struct {
    char name[MAX_NAME];
    int sizeKB;
    int blocksNeeded;
    /* Contiguous Allocation */
    int startBlock, length;
    /* Linked Allocation */
    int linkStart, linkEnd;
    /* Indexed Allocation */
    int indexBlock;
    int fileBlockTable[200];
} FileRecord;

Block *memHead = NULL;
Block **blockArr = NULL;
int n;
int memSizeKB, blockSizeKB;

FileRecord files[MAX_FILES];
int numFiles;

void create_memory() {
    printf("Main Memory size (in KB): ");
    scanf("%d", &memSizeKB);
    printf("Size of each block (in KB): ");
    scanf("%d", &blockSizeKB);

    n = memSizeKB / blockSizeKB;
    if (n <= 0) {
        printf("Invalid sizes entered. Memory must contain at least one block.\n");
        exit(1);
    }

    blockArr = (Block**)malloc(n * sizeof(Block*));

    Block *prev = NULL;
    for (int i = 0; i < n; i++) {
        Block *b = (Block*)malloc(sizeof(Block));
        b->id = i;
        b->free = 1;
        b->filename[0] = '\0';
        b->nextFileBlock = -1;
        b->nextMem = NULL;
        blockArr[i] = b;
        if (prev == NULL) memHead = b; else prev->nextMem = b;
        prev = b;
    }
    printf("Main memory created with %d blocks of %d KB each.\n", n, blockSizeKB);
}

void reset_memory() {
    for (int i = 0; i < n; i++) {
        blockArr[i]->free = 1;
        blockArr[i]->filename[0] = '\0';
        blockArr[i]->nextFileBlock = -1;
    }
}

int blocks_needed(int sizeKB) {
    return (sizeKB + blockSizeKB - 1) / blockSizeKB;
}

void input_files() {
    printf("\nNumber of files to be allocated: ");
    scanf("%d", &numFiles);

    for (int i = 0; i < numFiles; i++) {
        printf("Name of the File%d: ", i + 1);
        scanf("%s", files[i].name);
        printf("Size of the file%d (in KB): ", i + 1);
        scanf("%d", &files[i].sizeKB);
        files[i].blocksNeeded = blocks_needed(files[i].sizeKB);
    }
}

void contiguous_allocation() {
    reset_memory();
    printf("\nCONTIGUOUS ALLOCATION\n");

    for (int f = 0; f < numFiles; f++) {
        int needed = files[f].blocksNeeded;
        int allocated = 0;
        int attempts = 0;
        int maxAttempts = n * 10;

        while (!allocated && attempts < maxAttempts) {
            int start = rand() % n;
            attempts++;

            if (start + needed > n) continue;

            int ok = 1;
            for (int j = start; j < start + needed; j++) {
                if (!blockArr[j]->free) { ok = 0; break; }
            }

            if (ok) {
                for (int j = start; j < start + needed; j++) {
                    blockArr[j]->free = 0;
                    strcpy(blockArr[j]->filename, files[f].name);
                }
                files[f].startBlock = start;
                files[f].length = needed;
                allocated = 1;
            }
        }

        if (!allocated) {
            int start = -1;
            for (int s = 0; s + needed <= n && start == -1; s++) {
                int ok = 1;
                for (int j = s; j < s + needed; j++)
                    if (!blockArr[j]->free) { ok = 0; break; }
                if (ok) start = s;
            }
            if (start != -1) {
                for (int j = start; j < start + needed; j++) {
                    blockArr[j]->free = 0;
                    strcpy(blockArr[j]->filename, files[f].name);
                }
                files[f].startBlock = start;
                files[f].length = needed;
            } else {
                printf("Not enough contiguous memory for file \"%s\"!\n", files[f].name);
                files[f].startBlock = -1;
                files[f].length = 0;
            }
        }
    }

    printf("\nDirectory\n");
    printf("%-15s%-10s%-10s\n", "File Name", "Start", "Length");
    for (int f = 0; f < numFiles; f++) {
        if (files[f].startBlock != -1)
            printf("%-15s%-10d%-10d\n", files[f].name, files[f].startBlock, files[f].length);
        else
            printf("%-15s%-10s%-10s\n", files[f].name, "-", "ALLOC FAILED");
    }
}

void linked_allocation() {
    reset_memory();
    printf("\nLINKED ALLOCATION\n");

    for (int f = 0; f < numFiles; f++) {
        int needed = files[f].blocksNeeded;
        int start = -1, prev = -1;
        int gotAll = 1;

        for (int k = 0; k < needed; k++) {
            int allocated = 0, attempts = 0, maxAttempts = n * 10;
            int idx = -1;

            while (!allocated && attempts < maxAttempts) {
                int cand = rand() % n;
                attempts++;
                if (blockArr[cand]->free) { idx = cand; allocated = 1; }
            }
            if (!allocated) {
                for (int cand = 0; cand < n; cand++) {
                    if (blockArr[cand]->free) { idx = cand; allocated = 1; break; }
                }
            }
            if (!allocated) { gotAll = 0; break; }

            blockArr[idx]->free = 0;
            strcpy(blockArr[idx]->filename, files[f].name);
            blockArr[idx]->nextFileBlock = -1;

            if (prev == -1) start = idx; else blockArr[prev]->nextFileBlock = idx;
            prev = idx;
        }

        if (gotAll) {
            files[f].linkStart = start;
            files[f].linkEnd = prev;
        } else {
            printf("Not enough free memory for file \"%s\"!\n", files[f].name);
            files[f].linkStart = -1;
            files[f].linkEnd = -1;
        }
    }

    printf("\nDirectory\n");
    printf("%-15s%-10s%-10s\n", "File Name", "Start", "End");
    for (int f = 0; f < numFiles; f++) {
        if (files[f].linkStart != -1)
            printf("%-15s%-10d%-10d\n", files[f].name, files[f].linkStart, files[f].linkEnd);
        else
            printf("%-15s%-10s%-10s\n", files[f].name, "-", "-");
    }

    printf("\nIndividual File listing\n");
    for (int f = 0; f < numFiles; f++) {
        if (files[f].linkStart == -1) continue;
        printf("%-15s", files[f].name);
        int cur = files[f].linkStart;
        while (cur != -1) {
            printf("%d ", cur);
            cur = blockArr[cur]->nextFileBlock;
        }
        printf("\n");
    }
}

void indexed_allocation() {
    reset_memory();
    printf("\nINDEXED ALLOCATION\n");

    for (int f = 0; f < numFiles; f++) {
        int needed = files[f].blocksNeeded;

        int idxBlock = -1, attempts = 0, maxAttempts = n * 10;
        while (idxBlock == -1 && attempts < maxAttempts) {
            int cand = rand() % n;
            attempts++;
            if (blockArr[cand]->free) idxBlock = cand;
        }
        if (idxBlock == -1) {
            for (int cand = 0; cand < n; cand++) if (blockArr[cand]->free) { idxBlock = cand; break; }
        }
        if (idxBlock == -1) {
            printf("Not enough free memory for file \"%s\" (no index block available)!\n", files[f].name);
            files[f].indexBlock = -1;
            continue;
        }
        blockArr[idxBlock]->free = 0;
        strcpy(blockArr[idxBlock]->filename, files[f].name);
        files[f].indexBlock = idxBlock;

        int gotAll = 1;
        for (int k = 0; k < needed; k++) {
            int idx = -1, att = 0, maxAtt = n * 10;
            while (idx == -1 && att < maxAtt) {
                int cand = rand() % n;
                att++;
                if (blockArr[cand]->free) idx = cand;
            }
            if (idx == -1) {
                for (int cand = 0; cand < n; cand++) if (blockArr[cand]->free) { idx = cand; break; }
            }
            if (idx == -1) { gotAll = 0; break; }

            blockArr[idx]->free = 0;
            strcpy(blockArr[idx]->filename, files[f].name);
            files[f].fileBlockTable[k] = idx;
        }

        if (!gotAll) {
            printf("Not enough free data blocks for file \"%s\"!\n", files[f].name);
        }
    }

    printf("\nDirectory\n");
    printf("%-15s%-15s\n", "File Name", "Indexed Block");
    for (int f = 0; f < numFiles; f++) {
        if (files[f].indexBlock != -1)
            printf("%-15s%-15d\n", files[f].name, files[f].indexBlock);
        else
            printf("%-15s%-15s\n", files[f].name, "-");
    }

    printf("\nDisplay the Index table for all the files\n");
    printf("%-15s%-15s\n", "File Name", "Block Indexed");
    for (int f = 0; f < numFiles; f++) {
        if (files[f].indexBlock == -1) continue;
        for (int k = 0; k < files[f].blocksNeeded; k++) {
            if (k == 0)
                printf("%-15s%-15d\n", files[f].name, files[f].fileBlockTable[k]);
            else
                printf("%-15s%-15d\n", "", files[f].fileBlockTable[k]);
        }
    }
}

int main() {
    srand((unsigned int)time(NULL));

    printf("=== FILE ALLOCATION TECHNIQUES SIMULATOR ===\n\n");
    create_memory();
    input_files();

    printf("\nFile sizes and blocks required:\n");
    printf("%-15s%-12s%-15s\n", "File Name", "Size(KB)", "BlocksNeeded");
    for (int f = 0; f < numFiles; f++)
        printf("%-15s%-12d%-15d\n", files[f].name, files[f].sizeKB, files[f].blocksNeeded);

    int choice;
    do {
        printf("\nFILE ALLOCATION TECHNIQUES\n");
        printf("1. Contiguous\n");
        printf("2. Linked\n");
        printf("3. Indexed\n");
        printf("4. Exit\n");
        printf("Choose the Allocation scheme: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: contiguous_allocation(); break;
            case 2: linked_allocation(); break;
            case 3: indexed_allocation(); break;
            case 4: printf("Exiting program... Memory freed.\n"); break;
            default: printf("Invalid choice! Try again.\n");
        }
    } while (choice != 4);

    for (int i = 0; i < n; i++) free(blockArr[i]);
    free(blockArr);
    return 0;
}
