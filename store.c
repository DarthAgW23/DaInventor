//Store.c
/*
 * Implementation of store.h function
*/
#include <stdio.h>
#include <stdlib.h> //for malloc, free()
#include <string.h> //for strcmp, strcpy
#include "store.h"

//--- Collection of Basic Functions (8) ---
//1. 
// Open a brand-new, empty shop. 
// No products, no money, the first box will be batch #1.
void store_init(Store *s){
    s->products = NULL;
    s->carts = NULL;
    s->promo.active = 0;
    s->revenue = 0;
    s->cogs = 0;
    s->gift_cost = 0;
    s->next_batch_id = 1;
} //All set to zero / NULL except for the next_batch_id

//2. 
// "Do we sell P001?" 
// Looks through the catalog and gives you that product,
// or "no such product" (NULL).
Product *find_product(Store *s, const char *pid){
    Product* p = s->products;
    while (p != NULL){ //Look through the catalog
        if (strcmp(p->id, pid) == 0){
            return p; //Give you the product
        }
        p = p->next;
    }
    return NULL; //(Not found)
}

// 3. 
// "Put this delivery on the right shelf." 
// If the product is already in the catalog, use it. 
// If not, create a new catalog entry (with no price yet) in the right alphabetical spot.
Product *get_or_create_product(Store *s, const char *pid, const char *name){
    //If already exist --> get product
    Product *p = find_product(s, pid); 
    if (p != NULL) return p;

    //If not found:
    p = malloc(sizeof *p);
    if (p == NULL) exit(1);      //malloc can fail
    strcpy(p->id, pid);          //copy the product ID
    strcpy(p->name, name);       //copy the name (keeps spaces exactly)
    p->price = -1;
    p->head = NULL;
    p->tail = NULL;

    // Case A: goes at the front
    if (s->products == NULL || strcmp(pid, s->products->id) < 0){
        p->next = s->products;
        s->products = p;
    } else {
        // Case B: find the last product whose ID is smaller than pid
        Product *cur = s->products;
        while (cur->next != NULL && strcmp(cur->next->id, pid) < 0){
            cur = cur->next;
        }
        // link p in between cur and cur->next
        p->next = cur->next;
        cur->next = p;
    }

    //Algorithm goes here:
    /* Sorted insert (keeps the list in ID order):
     * A) empty list, or pid is smaller than the first ID -> insert at the front
     * B) otherwise walk until the next ID is not smaller, then insert after cur
     * Example: P001 -> P003 -> P005, insert P004 -> cur stops at P003
    */
    return p;
}

// 4. 
// A new box arrives: 
// Put it at the back of that product's queue of boxes.
void add_batch(Product *p, int id, int qty, int cost){
    Batch *b = malloc(sizeof *b);
    if (b == NULL) exit(1);

    //Store the passed argument
    b->id = id;
    b->quantity = qty;
    b->cost = cost;

    b->next = NULL;

    // Empty list: new box is also the first box.
    // Otherwise: link it after the current last box.
    if (p->tail == NULL){
        p->head = b;
    } else {
        p->tail->next = b;
    }
    p->tail = b;
}

//5. 
// "How many units do we have in total?" 
// Adds up all the boxes.
int product_stock(const Product *p){
    int total = 0;
    const Batch* b = p->head; //Set the batch to the first batch
    while(b != NULL){
        total += b->quantity; //Add up all the units quantity
        b = b->next; //Move on
    }
    return total;
}

//6. Appendix B: finish_first_job
// The oldest box is empty: 
// throw it away (free) so the next box becomes the front.
void remove_first_batch(Product *p){
    Batch *b = p->head;
    if (b == NULL) return;
    p->head = b->next; //the second box becomes the front

    // If we removed the only box, the list is empty:
    // tail must not keep pointing to the freed box.
    if (p->head == NULL){
        p->tail = NULL;
    }
    
    //Free the box
    free (b);
}

//7. Appendix B: free_printers
//Close the shop: 
// throw away everything (free all memory).
void store_free(Store *s){
    Product *p = s->products;          // start at the first product
    while (p != NULL){                 // for every product...
        Product *next = p->next;       // save next BEFORE freeing p

        while (p->head != NULL){       // free all its boxes
            remove_first_batch(p);
        }

        free(p);                       // free the product itself
        p = next;                      // move on to the next product
    }
    s->products = NULL;                // the list is now empty
    /* TODO: free carts */
}

//8.
// Sell qty units, oldest box first (FIFO).
// Empty boxes are freed right away. Returns the total cost taken.
int take_stock(Product *p, int qty){
    int cost = 0;
    while (qty > 0){
        Batch *b = p->head;                                   // oldest box
        int take = (qty < b->quantity) ? qty : b->quantity;       // the smaller of qty and b->quantity
        cost += take * b->cost;                               // units taken × this box's cost
        b->quantity -= take;
        qty -= take;
        if (b->quantity == 0) remove_first_batch(p);         // empty box: free it NOW (rule 1.1)
    }
    return cost;
}

//--- Collection of Commands () ---
//1. IMPORT <file>
//Import:
// * Imports a stock file and creates products as needed.
// * New products have no price yet. 
void import_file(Store *s, const char *filename){
    FILE *fp = fopen(filename, "r");
    if (fp == NULL){
        printf("ERR FILE_OPEN\n");     // the error from Section 3.2
        return;                      // nothing changed: good
    }

    char line[256];
    int count = 0;
    while (fgets(line, sizeof line, fp) != NULL){
        line[strcspn(line, "\r\n")] = '\0';

        char *p1 = strstr(line, "###");   // end of the product ID
        char *p2 = strstr(line, "@@@");   // end of the name
        char *p3 = strstr(line, "&&&");   // end of the quantity

        // 1. copy the ID: from line[0] up to p1
        char pid[16];
        int len = p1 - line;              // how many characters
        strncpy(pid, line, len);
        pid[len] = '\0';

        // 2. copy the name: from p1 + 3 up to p2  (keep spaces!)
        char name[32];
        int nlen = p2 - (p1 + 3);
        strncpy(name, p1+3, nlen);
        name[nlen] = '\0';                         

        // 3. numbers: quantity starts at p2 + 3, cost at p3 + 3
        int qty  = atoi(p2 + 3);
        int cost = atoi(p3 + 3);

        // 4. put it on the shelf
        Product *p = get_or_create_product(s, pid, name);
        add_batch(p, s->next_batch_id, qty, cost);
        s->next_batch_id++;   // next batch gets the next ID
        count++;
    }
    fclose(fp);
    printf("OK IMPORT %d\n", count);
}

//2. PRICE <pid> <price>
// Sets or updates the selling price of a product. 
void set_price(Store *s, const char *pid, int price){
    Product *p = find_product(s, pid);
    if (p == NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    } 
    p->price = price;
    printf("OK PRICE %s %d\n", pid, price);
}

//3. QUERY <pid>
// Shows the price, stock and batches of a product.
void query_product(Store *s, const char *pid){
    Product *p = find_product(s, pid);
    if (p == NULL){
        printf("ERR NO_PRODUCT\n"); 
        return;        
    }

    printf("QUERY %s %s price=", p->id, p->name);
    if (p->price == -1) printf("none");
    else                printf("%d", p->price);
    printf(" stock=%d\n", product_stock(p));

    Batch *b = p->head;
    while (b != NULL){
        printf("  #%d qty=%d cost=%d\n", b->id, b->quantity, b->cost);   // "  #1 qty=2 cost=100\n"
        b = b->next;
    }
}

//4. REPORT
// Shows the stock value and the accumulated profit and loss. 
void print_report(Store *s){
    printf("REPORT\n");

    Product *p = s->products;
    while (p != NULL){
        int stock = product_stock(p);
        if (stock > 0){
            int value = 0;
            Batch *b = p->head;
            while (b != NULL){
                value += b->quantity * b->cost;                 // quantity × cost of this box
                b = b->next;
            }
            printf("  %s stock=%d value=%d\n", p->id, stock, value); // "  P001 stock=6 value=680\n"
        }
        p = p->next;
    }

    printf("REVENUE %d\n", s->revenue);
    printf("COGS %d\n", s->cogs);
    printf("GIFTCOST %d\n", s->gift_cost);
    printf("PROFIT %d\n", s->revenue - s->cogs - s->gift_cost); // calculate it
}
