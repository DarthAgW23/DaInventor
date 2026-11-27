//Store.c
/*
 * Implementation of store.h function
*/
#include <stdio.h>
#include <stdlib.h> //for malloc, free()
#include <string.h> //for strcmp, strcpy
#include "store.h"

//--- Collection of Functions (7) ---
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

