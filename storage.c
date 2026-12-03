/* storage.c: SAVE and LOAD in the Appendix A format. */
#include <stdio.h>
#include <string.h>
#include "storage.h"
#include "cart.h"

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