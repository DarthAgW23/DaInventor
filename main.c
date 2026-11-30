/*
 * main.c
 * Reads one command per line from standard input
 * and calls the matching function. Nothing else.
 */
#include <stdio.h>
#include <string.h>
#include "store.h"

int main(void) {
    Store s;              // the whole shop
    char line[256];       // one input line (max 128 chars + room to spare)
    char cmd[32];         // the command word, e.g. "IMPORT"

    store_init(&s);       // open an empty shop

    while (fgets(line, sizeof line, stdin) != NULL) {   // read lines until input ends
        line[strcspn(line, "\r\n")] = '\0';             // remove \n and \r at the end
        if (sscanf(line, "%31s", cmd) != 1) continue;   // skip an empty line

        if (strcmp(cmd, "QUIT") == 0) {
            printf("BYE\n");
            break;
        } else if (strcmp(cmd, "IMPORT") == 0) {
            char file[129];
            sscanf(line, "%*s %128s", file);   /* %*s skips the word "IMPORT" */
            import_file(&s, file);
        }
        /* Monday: else if (strcmp(cmd, "IMPORT") == 0) { ... } */
    }

    store_free(&s);       // free all memory
    return 0;             // must return 0
}