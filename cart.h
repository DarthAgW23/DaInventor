#ifndef CART_H
#define CART_H

#include "store.h"

/* ---- helpers ---- */
Cart *find_cart(Store *s, const char *cid);       /* NULL if missing or closed */
void free_all_carts(Store *s);                    /* QUIT (and LOAD later) */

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

#endif
