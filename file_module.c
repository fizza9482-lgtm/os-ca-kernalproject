#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOTAL_BLOCKS 20
int diskBlocks[TOTAL_BLOCKS] = {0};

int createFile(const char *filename, int blocksNeeded) {
    int start = -1, count = 0;
    for (int i = 0; i < TOTAL_BLOCKS; i++) {
        if (diskBlocks[i] == 0) {
            if (count == 0) start = i;
            count++;
            if (count == blocksNeeded) break;
        } else {
            count = 0;
            start = -1;
        }
    }

    if (count < blocksNeeded) {
        printf("[DISK] ERROR: Not enough space for '%s'\n", filename);
        return -1;
    }

    for (int i = start; i < start + blocksNeeded; i++) {
        diskBlocks[i] = 1;
    }

    FILE *fp = fopen(filename, "w");
    if (fp != NULL) {
        fclose(fp);
    }

    printf("[FILE] created '%s' (ALLOCATED)\n", filename);
    printf("[DISK] allocated blocks %d-%d (%d units) for '%s'\n",
           start, start + blocksNeeded - 1, blocksNeeded, filename);
    return start;
}

void writeFile(const char *filename, const char *data) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("[IO] ERROR: Unable to open '%s' for writing\n", filename);
        return;
    }
    fprintf(fp, "%s", data);
    fclose(fp);
    printf("[IO] wrote %zu bytes to '%s'\n", strlen(data), filename);
}

void readFile(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("[IO] ERROR: Unable to open '%s' for reading\n", filename);
        return;
    }
    char buffer[128];
    if (fgets(buffer, sizeof(buffer), fp) != NULL) {
        printf("[IO] read from '%s': \"%s\"\n", filename, buffer);
    }
    fclose(fp);
}

void scheduleDiskSSTF(int requests[], int n, int head) {
    int visited[20] = {0};
    int totalMovement = 0;

    printf("[DISK] SSTF scheduling started at track %d\n", head);
    for (int i = 0; i < n; i++) {
        int minDist = 99999, idx = -1;
        for (int j = 0; j < n; j++) {
            if (!visited[j]) {
                int dist = abs(head - requests[j]);
                if (dist < minDist) {
                    minDist = dist;
                    idx = j;
                }
            }
        }
        visited[idx] = 1;
        totalMovement += minDist;
        printf("[DISK] head moved %d -> %d (seek %d units)\n", head, requests[idx], minDist);
        head = requests[idx];
    }
    printf("[DISK] scheduling complete, total head movement: %d units\n", totalMovement);
}

void releaseFile(const char *filename, int start, int blocksNeeded) {
    for (int i = start; i < start + blocksNeeded; i++) {
        diskBlocks[i] = 0;
    }
    printf("[DISK] blocks %d-%d freed for '%s'\n", start, start + blocksNeeded - 1, filename);
    printf("[FILE] '%s' CLOSED, resources released\n", filename);
}

int main() {
    int start1 = createFile("data1.txt", 4);
    int start2 = createFile("log.txt", 3);

    writeFile("data1.txt", "Kernel Module 5 Data");
    readFile("data1.txt");

    int requests[] = {45, 20, 80, 35};
    scheduleDiskSSTF(requests, 4, 50);

    if (start1 != -1) releaseFile("data1.txt", start1, 4);
    if (start2 != -1) releaseFile("log.txt", start2, 3);

    return 0;
}
