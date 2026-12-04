/* storage.c: SAVE and LOAD in the Appendix A format. */
#include <stdio.h>
#include <string.h>
#include "storage.h"
#include "cart.h"

//SAVE <file>
/* Write the store in the Appendix A format. Prints OK SAVE or ERR FILE_OPEN. */
//Saves the system data to the given file. Carts are not saved. 
void cmd_save(const Store *s, const char *filename) {
    const Product *p;
    const Batch *b;
    int count;
    FILE *fp = fopen(filename, "w");          /* create or overwrite */

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;                                   /* nothing changed */
    }

    /* 1. NEXT_BATCH */
    fprintf(fp, "NEXT_BATCH %d\n", s->next_batch_id);

    /* 2. PRODUCTS: the count first, then 2 lines per product */
    count = 0;
    for (p = s->products; p != NULL; p = p->next) count++;
    fprintf(fp, "PRODUCTS %d\n", count);
    for (p = s->products; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->id, p->price);
        fprintf(fp, "%s\n",p->name);
    }

    /* 3. PROMO: "PROMO 0" with no line, or "PROMO 1" + one line */
    if (s->promo.active != 0) {
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n", s->promo.a, s->promo.n, s->promo.b, s->promo.p);
    } else {
        fprintf(fp, "PROMO 0\n");
    }

    /* 4. TOTALS */
    fprintf(fp, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);

    /* 5. BATCHES: count every batch of every product, then print them.
          Format per line: <pid> <batch_id> <qty> <unit_cost> */
    int batch_count = 0;
    for (p = s->products; p != NULL; p = p->next){
        for (b = p->head; b != NULL; b = b->next){
            batch_count++;
        }
    }
    fprintf(fp, "BATCHES %d\n", batch_count);
    for (p = s->products; p != NULL; p = p->next){
        for (b = p->head; b != NULL; b = b->next){
            fprintf(fp, "%s %d %d %d\n", p->id, b->id, b->quantity, b->cost);
        }
    }

    fclose(fp);
    printf("OK SAVE\n");
}

//LOAD <file>
/* Replaces all data with the file's data and closes all carts. Prints OK LOAD or ERR FILE_OPEN. */
//Replaces the current data with the data in the file. On success, all carts are closed.
void cmd_load(Store *s, const char *filename){
    char line[256];          /* one line of the file */
    char name[256];          /* a name line */
    char pid[16];
    int count, i, price, id, qty, cost;
    Product *prod;
    FILE *fp = fopen(filename, "r");          /* open for reading */

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;                                   /* nothing changed */
    }

    /* The file opened, so now throw the old shop away */
    free_all_carts(s);                            /* LOAD closes all carts */
    store_free(s);                                /* free all products and batches */
    store_init(s);                                /* back to an empty shop */

    /* 1. NEXT_BATCH */
    fgets(line, sizeof line, fp);
    sscanf(line, "NEXT_BATCH %d", &s->next_batch_id);

    /* 2. PRODUCTS: 2 lines per product */
    fgets(line, sizeof line, fp);
    sscanf(line, "PRODUCTS %d", &count);
    for (i = 0; i < count; i++) {
        fgets(line, sizeof line, fp);             /* "<pid> <price>" */
        sscanf(line, "%15s %d", pid, &price);
        fgets(name, sizeof name, fp);             /* the whole name line */
        name[strcspn(name, "\r\n")] = '\0';       /* cut only \r and \n, use strcspn */
        prod = get_or_create_product(s, pid, name);
        prod->price = price;                                  /* give it its saved price */
    }

    /* 3. PROMO */
    fgets(line, sizeof line, fp);
    sscanf(line, "PROMO %d", &count);
    if (count == 1) {
        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d %15s %d", s->promo.a, &s->promo.n, s->promo.b, &s->promo.p);  /* straight into s->promo */
        s->promo.active = 1;                                                               /* the promotion is on */
    }

    /* 4. TOTALS */
    fgets(line, sizeof line, fp);
    sscanf(line, "TOTALS %d %d %d", &s->revenue, &s->cogs, &s->gift_cost);

    /* 5. BATCHES: in FIFO order per product, so adding at the tail keeps the order */
    fgets(line, sizeof line, fp);
    sscanf(line, "BATCHES %d", &count);
    for (i = 0; i < count; i++) {
        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d %d %d", pid, &id, &qty, &cost);
        prod = find_product(s, pid);             /* the product this batch belongs to */
        add_batch(prod, id, qty, cost);                             /* keep the saved batch ID! */
    }

    fclose(fp);
    printf("OK LOAD\n");
}