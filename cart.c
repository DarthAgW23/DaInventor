//Cart.c
/*
 * Implementation of cart.h: open carts, ADD, and (Step 2b) CHECKOUT.
 * A cart is removed and freed when it is checked out, so
 * "in the s->carts list" == "open". A closed cart is simply not found.
 */
#include <stdio.h>
#include <stdlib.h> //for malloc, free, exit
#include <string.h> //for strcmp, strcpy
#include "cart.h"

//--- Helpers ---
// "Is cart C1 open?"
// Looks through the open carts and gives you that cart, or NULL.
Cart *find_cart(Store *s, const char *cid){
    Cart *c = s->carts;
    while (c != NULL){
        if (strcmp(c->id, cid) == 0){   //same text (strcmp, not ==)
            return c;
        }
        c = c->next;
    }
    return NULL;                         //missing or already closed
}

// Close every open cart: free each cart's items, then the cart itself.
// Same shape as store_free (inner list first, then the outer node).
void free_all_carts(Store *s){
    Cart *c = s->carts;
    while (c != NULL){
        Cart *next_cart = c->next;       //save next BEFORE freeing c

        CartItem *it = c->items;
        while (it != NULL){
            CartItem *next_item = it->next;   //save next BEFORE freeing it
            free(it);
            it = next_item;
        }

        free(c);
        c = next_cart;
    }
    s->carts = NULL;                     //no open carts left
}

//--- Commands ---
//CART <cid>
// Creates an empty cart. The order of carts does not matter,
// so the new cart is pushed at the front of the list.
void cmd_cart(Store *s, const char *cid){
    Cart *c = malloc(sizeof *c);
    if (c == NULL) exit(1);
    strcpy(c->id, cid);
    c->items = NULL;          //a new cart is empty
    c->next  = s->carts;      //the old first cart comes after the new one
    s->carts = c;             //the new cart is now the first
    printf("OK CART %s\n", cid);
}

//ADD <cid> <pid> <qty>
// Adds qty of a product to a cart (quantities add up).
// Checks the cart first, then the product. Does not check price or stock.
void cmd_add(Store *s, const char *cid, const char *pid, int qty){
    Cart *c = find_cart(s, cid);
    if (c == NULL){                       //1. cart first
        printf("ERR NO_CART\n");
        return;
    }
    if (find_product(s, pid) == NULL){    //2. then product
        printf("ERR NO_PRODUCT\n");
        return;
    }

    /* A) product already in the cart: add up and print the TOTAL */
    CartItem *it = c->items;
    while (it != NULL){
        if (strcmp(it->pid, pid) == 0){
            it->quantity += qty;
            printf("OK ADD %s %s %d\n", cid, pid, it->quantity);
            return;
        }
        it = it->next;
    }

    /* B) new item: sorted insert by pid (same idea as get_or_create_product),
          so CHECKOUT can walk the items in product ID order */
    CartItem *n = malloc(sizeof *n);
    if (n == NULL) exit(1);
    strcpy(n->pid, pid);
    n->quantity = qty;

    // Case A: empty cart, or pid is smaller than the first item -> front
    if (c->items == NULL || strcmp(pid, c->items->pid) < 0){
        n->next = c->items;
        c->items = n;
    } else {
        // Case B: walk to the last item whose pid is smaller, insert after it
        CartItem *cur = c->items;
        while (cur->next != NULL && strcmp(cur->next->pid, pid) < 0){
            cur = cur->next;
        }
        n->next = cur->next;
        cur->next = n;
    }

    printf("OK ADD %s %s %d\n", cid, pid, qty);   //new item: total == qty
}

