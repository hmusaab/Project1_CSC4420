/* This file contains functions that are not part of the visible interface.
 * So they are essentially helper functions.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simfs.h"

/* Internal helper functions first.
 */

FILE *
openfs(char *filename, char *mode)
{
    FILE *fp;
    if((fp = fopen(filename, mode)) == NULL) {
        perror("openfs");
        exit(1);
    }
    return fp;
}

void
closefs(FILE *fp)
{
    if(fclose(fp) != 0) {
        perror("closefs");
        exit(1);
    }
}

/* File system operations: creating, deleting, reading from, and writing to files.
 */
// Signatures omitted; design as you wish.
int createfile(FILE *fs, char *filename) {

    fentry fentries[MAXFILES];

    // Read existing file entries
    fseek(fs, 0, SEEK_SET);
    fread(fentries, sizeof(fentry), MAXFILES, fs);

    // Check if file exists
    for (int i = 0; i < MAXFILES; i++) {
        if (strcmp(fentries[i].name, filename) == 0) {
            fprintf(stderr, "createfile: file already exists\n");
            return -1;
        }
    }

    // Find empty slot
    for (int i = 0; i < MAXFILES; i++) {
        if (fentries[i].name[0] == '\0') {

            strcpy(fentries[i].name, filename);
            fentries[i].size = 0;
            fentries[i].firstblock = -1;

            // Write back
            fseek(fs, 0, SEEK_SET);
            fwrite(fentries, sizeof(fentry), MAXFILES, fs);

            return 0;
        }
    }

    fprintf(stderr, "createfile: no space\n");
    return -1;
}

int writefile(FILE *fs, char *filename, int start, int length) {

    fentry fentries[MAXFILES];
    fnode fnodes[MAXBLOCKS];

    // Read metadata
    fseek(fs, 0, SEEK_SET);
    fread(fentries, sizeof(fentry), MAXFILES, fs);
    fread(fnodes, sizeof(fnode), MAXBLOCKS, fs);

    // 1. Find file
    int fileIndex = -1;
    for (int i = 0; i < MAXFILES; i++) {
        if (strcmp(fentries[i].name, filename) == 0) {
            fileIndex = i;
            break;
        }
    }

    if (fileIndex == -1) {
        fprintf(stderr, "writefile: file not found\n");
        return -1;
    }

    // 2. Find free block
    int freeNode = -1;
    for (int i = 0; i < MAXBLOCKS; i++) {
        if (fnodes[i].blockindex < 0) {
            freeNode = i;
            break;
        }
    }

    if (freeNode == -1) {
        fprintf(stderr, "writefile: no free blocks\n");
        return -1;
    }

    // 3. Prepare buffer
    char buffer[BLOCKSIZE] = {0};

    fread(buffer, 1, length, stdin);  // read input like "hello"

    // 4. Write to disk
    fnodes[freeNode].blockindex = freeNode;
    fnodes[freeNode].nextblock = -1;

    fentries[fileIndex].firstblock = freeNode;
    fentries[fileIndex].size = length;

    // Write metadata back
    fseek(fs, 0, SEEK_SET);
    fwrite(fentries, sizeof(fentry), MAXFILES, fs);
    fwrite(fnodes, sizeof(fnode), MAXBLOCKS, fs);

    // Write actual data block
    fseek(fs, freeNode * BLOCKSIZE, SEEK_SET);
    fwrite(buffer, 1, BLOCKSIZE, fs);

    return 0;
}

int readfile(FILE *fs, char *filename, int start, int length) {

    fentry fentries[MAXFILES];
    fnode fnodes[MAXBLOCKS];

    // Read metadata
    fseek(fs, 0, SEEK_SET);
    fread(fentries, sizeof(fentry), MAXFILES, fs);
    fread(fnodes, sizeof(fnode), MAXBLOCKS, fs);

    // Find file
    int fileIndex = -1;
    for (int i = 0; i < MAXFILES; i++) {
        if (strcmp(fentries[i].name, filename) == 0) {
            fileIndex = i;
            break;
        }
    }

    if (fileIndex == -1) {
        fprintf(stderr, "readfile: file not found\n");
        return -1;
    }

    int block = fentries[fileIndex].firstblock;

    if (block == -1) {
        fprintf(stderr, "readfile: empty file\n");
        return -1;
    }

    char buffer[BLOCKSIZE];

    fseek(fs, block * BLOCKSIZE, SEEK_SET);
    fread(buffer, 1, BLOCKSIZE, fs);

    fwrite(buffer + start, 1, length, stdout);

    return 0;
}


int deletefile(FILE *fs, char *filename) {

    fentry fentries[MAXFILES];
    fnode fnodes[MAXBLOCKS];

    // Read metadata
    fseek(fs, 0, SEEK_SET);
    fread(fentries, sizeof(fentry), MAXFILES, fs);
    fread(fnodes, sizeof(fnode), MAXBLOCKS, fs);

    // Find file
    int fileIndex = -1;
    for (int i = 0; i < MAXFILES; i++) {
        if (strcmp(fentries[i].name, filename) == 0) {
            fileIndex = i;
            break;
        }
    }

    if (fileIndex == -1) {
        fprintf(stderr, "deletefile: file not found\n");
        return -1;
    }

    int block = fentries[fileIndex].firstblock;

    // Free blocks AND clear data
    while (block != -1) {
        int next = fnodes[block].nextblock;

        // ZERO OUT BLOCK DATA
        char zero[BLOCKSIZE] = {0};
        fseek(fs, block * BLOCKSIZE, SEEK_SET);
        fwrite(zero, 1, BLOCKSIZE, fs);

        // Mark node as free
        fnodes[block].blockindex = -block;
        fnodes[block].nextblock = -1;

        block = next;
    }

    // Properly reset file entry
    strcpy(fentries[fileIndex].name, "");
    fentries[fileIndex].size = 0;
    fentries[fileIndex].firstblock = -1;  

    // Write back metadata
    fseek(fs, 0, SEEK_SET);
    fwrite(fentries, sizeof(fentry), MAXFILES, fs);
    fwrite(fnodes, sizeof(fnode), MAXBLOCKS, fs);

    return 0;
}

