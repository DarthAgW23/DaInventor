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
//1.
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

//2.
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

//3.
// Close a cart: unlink it from s->carts, then free its items and the cart.
void remove_cart(Store *s, Cart *target){
    if (s->carts == target){              // Case A: it is the first cart
        s->carts = target->next;
    } else {                              // Case B: find the cart before it
        Cart *prev = s->carts;
        while (prev->next != target) prev = prev->next;
        prev->next = target->next;           // jump over target
    }
   
    //Free the cart
    CartItem *it = target->items;          // start at target's first item
    while (it != NULL){
        CartItem *next_item = it->next;    // save next BEFORE freeing it
        free(it);
        it = next_item;
    }

    free(target);
}

//4.
// Pick the gift: among products with a price AND stock,
// the smallest (price - cost of oldest batch) wins; tie -> smallest ID.
// Returns NULL if no product can be chosen.g->head->quantity
Product *choose_gift(Store *s){
    Product *best = NULL;
    int best_margin = 0;
    Product *p;
    for (p = s->products; p != NULL; p = p->next){
        if (p->price == -1 || p->head == NULL) continue;   /* skip: no price, or no stock */
        int margin = p->price - p->head->cost;                /* cost of the OLDEST batch */
        if (best == NULL || margin < best_margin){
            best = p;
            best_margin = margin;
        }
    }
    return best;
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

//CHECKOUT <cid>
//Check -> price -> FIFO -> gifts -> totals; always closes the cart.
// Checks out as described in Section 3. 
// An existing cart is closed whether checkout succeeds or fails.
void cmd_checkout(Store *s, const char *cid){
    Cart *c = find_cart(s, cid);
    if (c == NULL){ printf("ERR NO_CART\n"); return; }
    CartItem *it;

    /* 1. CHECK: nothing changes yet. First error: print, close cart, stop */
    for (it = c->items; it != NULL; it = it->next){
        Product *p = find_product(s, it->pid);
        if (p->price == -1){ printf("ERR NO_PRICE\n"); 
            remove_cart(s, c); 
            return; 
        }
        
        if (product_stock(p) < it->quantity){ 
            printf("ERR INSUFFICIENT %s\n", it->pid); 
            remove_cart(s, c); 
            return; 
        }
    }

    /* 2. PRICE: print the receipt lines, add up TOTAL */
    printf("RECEIPT %s\n", cid);
    int total = 0;

    int qtyA = 0;                         /* 0 if A is not in the cart */
    if (s->promo.active){
        CartItem *x;
        for (x = c->items; x != NULL; x = x->next){
            if (strcmp(x->pid, s->promo.a) == 0) qtyA = x->quantity;
        }
    }

    for (it = c->items; it != NULL; it = it->next){
        Product *p = find_product(s, it->pid);
        int P = 100;
        if (s->promo.active && strcmp(it->pid, s->promo.b) == 0 && qtyA >= s->promo.n){
            P = s->promo.p;
        }
        int subtotal = (p->price * it->quantity * P + 50) / 100;   /* unchanged */
        if (P != 100)
            printf("  %s x%d @%d *%d%% = %d\n", it->pid, it->quantity, p->price, P, subtotal);
        else
            printf("  %s x%d @%d = %d\n", it->pid, it->quantity, p->price, subtotal);
        total += subtotal;
    }

    /* 3. TAKE STOCK (FIFO) */
    int cost = 0;
    for (it = c->items; it != NULL; it = it->next) {
        Product *p = find_product(s, it->pid);
        cost += take_stock(p, it->quantity);
    }

   /* 4. GIFTS: TOTAL and COST come first, then gift lines, then PROFIT */
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    int gift = 0;                 /* total cost of the gifts */
    int given = 0;                /* how many gifts we gave */
    int want = total / 1000;           /* 1 per full 1,000 of TOTAL */
    int k;
    for (k = 0; k < want; k++){
        Product *g = choose_gift(s);        /* choose AGAIN every time */
        if (g == NULL) break;               /* nothing left to give: stop */
        int unit = take_stock(g, 1);        /* 1 unit, FIFO; returns its cost */
        printf("GIFT %s @%d\n", g->id, unit);
        gift += unit;
        given++;
    }
    if (given == 0) printf("GIFT none\n");
    if (given < want) printf("GIFT_SHORT %d\n", want - given); //Missing gift
    printf("PROFIT %d\n", total - cost - gift);

    /* 5. TOTALS */
    s->revenue   += total;
    s->cogs      += cost;
    s->gift_cost += gift;

    remove_cart(s, c);        /* after this line, c is freed: don't use it */
}

//PROMO <A> <N> <B> <P>
// Sets the promotion. 
// A new PROMO simply overwrites the old one.
void cmd_promo(Store *s, const char *a, int n, const char *b, int p){
    s->promo.active = 1;
    strcpy(s->promo.a, a);
    s->promo.n = n;
    strcpy(s->promo.b, b);
    s->promo.p = p;
    printf("OK PROMO\n");
}



