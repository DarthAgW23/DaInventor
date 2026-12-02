#ifndef CART_H
#define CART_H

#include "store.h"

/* ---- helpers ---- */
Cart *find_cart(Store *s, const char *cid);       /* NULL if missing or closed */
void free_all_carts(Store *s);                    /* QUIT (and LOAD later) */
// Close a cart: unlink it from s->carts, then free its items and the cart.
void remove_cart(Store *s, Cart *target);         /* close one cart: unlink + free */
Product *choose_gift(Store *s);                 /* best gift product, or NULL if none */

/* ---- commands ---- */
//CART <cid>
//Creates an empty cart.
void cmd_cart(Store *s, const char *cid);
//ADD <cid> <pid> <qty>
//Adds qty to the cart (sorted by pid). Checks cart, then product.
void cmd_add(Store *s, const char *cid, const char *pid, int qty);
//CHECKOUT <cid>
//Check -> price -> FIFO -> gifts -> totals; always closes the cart.
void cmd_checkout(Store *s, const char *cid);     /* Step 2b */
//PROMO <A> <N> <B> <P>
//Sets the promotion: 
//* when the quantity of A is at least N, B is sold at P% of its price. 
//A new promotion replaces the old one. 
void cmd_promo(Store *s, const char *a, int n, const char *b, int p);
#endif
