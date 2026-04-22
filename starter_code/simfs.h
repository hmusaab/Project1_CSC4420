#include <stdio.h>
#include "simfstypes.h"

/* File system operations */
void printfs(char *);
void initfs(char *);
int createfile(FILE *fs, char *filename);
int writefile(FILE *fs, char *filename, int start, int length);
int readfile(FILE *fs, char *filename, int start, int length);
int deletefile(FILE *fs, char *filename);

/* Internal functions */
FILE *openfs(char *filename, char *mode);
void closefs(FILE *fp);
