/*
 * main.c
 * Reads one command per line from standard input
 * and calls the matching function. Nothing else.
 */
#include <stdio.h>
#include <string.h>
#include "store.h"
#include "cart.h"
#include "storage.h"

int main(void) {
    Store s;              // the whole shop
    char line[256];       // one input line (max 128 chars + room to spare)
    char cmd[32];         // the command word, e.g. "IMPORT"

    store_init(&s);       // open an empty shop

    while (fgets(line, sizeof line, stdin) != NULL) {   // read lines until input ends
        line[strcspn(line, "\r\n")] = '\0';             // remove \n and \r at the end
        if (sscanf(line, "%31s", cmd) != 1) continue;   // skip an empty line

        if (strcmp(cmd, "QUIT") == 0) { //QUIT
            printf("BYE\n");
            break;
        } else if (strcmp(cmd, "IMPORT") == 0) { //IMPORT
            char file[129];
            sscanf(line, "%*s %128s", file);  //<file> /* %*s skips the word "IMPORT" */
            import_file(&s, file);
        } else if (strcmp(cmd, "PRICE") == 0) { //PRICE
            char pid[16];
            int price;
            sscanf(line, "%*s %15s %d", pid, &price); //<pid> <price>
            set_price(&s, pid, price); //Set the price
        } else if (strcmp(cmd, "QUERY") == 0) { //QUERY
            char pid[16];
            sscanf(line, "%*s %15s", pid); //<pid>
            query_product(&s, pid); //Asking for the product
        } else if (strcmp(cmd, "REPORT") == 0) { //REPORT
            print_report(&s);
        } else if (strcmp(cmd, "CART") == 0) { //CART
            char cid[16];
            sscanf(line, "%*s %15s", cid); //<cid>
            cmd_cart(&s, cid);
        } else if (strcmp(cmd, "ADD") == 0) { //ADD
            char cid[16], pid[16];
            int qty;
            sscanf(line, "%*s %15s %15s %d", cid, pid, &qty); //<cid> <pid> <qty>
            cmd_add(&s, cid, pid, qty);
        } else if (strcmp(cmd, "CHECKOUT") == 0) { //CHECKOUT
            char cid[16];
            sscanf(line, "%*s %15s", cid); //<cid>
            cmd_checkout(&s, cid);
        } else if (strcmp(cmd, "PROMO") == 0) { //PROMO
            char a[16], b[16];
            int n, p;
            sscanf(line, "%*s %15s %d %15s %d", a, &n, b, &p); //<A> <N> <B> <P>
            cmd_promo(&s, a, n, b, p);
        } else if (strcmp(cmd, "SAVE") == 0){ //SAVE
            char fp[129];
            sscanf(line, "%*s %128s", fp); //<file>
            cmd_save(&s, fp);
        } else if (strcmp(cmd, "LOAD") == 0){ //LOAD
            char fp[129];
            sscanf(line, "%*s %128s", fp); //<file>
            cmd_load(&s, fp);
        }
        
    }
    
    free_all_carts(&s);   // close every open cart
    store_free(&s);       // free all memory
    return 0;             // must return 0
}