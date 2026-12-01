//Store.h
/*
 * Store Inventory and Multi-Batch Pricing System
 *
 * Data structures for the shop (products, batches, carts, promotion)
 * and the basic product and batch functions implemented in store.c.
 */

#ifndef STORE_H //Save guard rails, to avoid the header run twice
#define STORE_H

//--- Collection of structs needed (6: 4 linked list) ---
typedef struct Batch{ //One box of stock from a delivery
    int id;                 /* batch number: 1, 2, 3, ... (global) */
    int quantity;           /* units left in this box */
    int cost;               /* what one unit cost the shop*/
    struct Batch* next;     /* next (newer) box, or NULL */
} Batch; //To make a shortcut

typedef struct Product{ //One shelf in the shop, e.g. Coffee Beans
    char id[16];           /* e.g. "P001": max 15 chars + '\0' */
    char name[32];         /* e.g. "Coffee Beans": max 31 chars + '\0' */
    int price;              /* selling price, -1 = no price yet */
    Batch* head;            /* oldest box: sell from here */
    Batch* tail;            /* newest box: new boxes go here */
    struct Product* next;   /* next product in ID order, or NULL */
} Product;

typedef struct CartItem{ //One line in a basket: "3 × P001" (The items in a cart)
    char pid[16];           /* product ID */
    int quantity;           /* total quantity after all ADDs */
    struct CartItem *next;  /* next item in product ID order */
} CartItem;

typedef struct Cart{ //One customer's basket (The customer cart)
    char id[16];           /* e.g. "C1" */
    CartItem *items;       /* first item, or NULL if empty */
    struct Cart *next;     /* next open cart */
} Cart;

typedef struct Promo{ //The sale sign: "buy 3+ coffee → mug 80%"
    int active;             /* 0 = no promotion yet, 1 = set */
    char a[16];             /* product A */
    int n;                  /* minimum quantity of A */
    char b[16];             /* product B (the discounted one) */
    int p;                  /* percent of B's price */
} Promo; //The promotion: if qty of A >= n, B costs p% 

typedef struct Store{ //The whole shop
    Product *products;      /* first product (sorted by ID) */
    Cart *carts;            /* first open cart */
    Promo promo;            /* the current promotion */
    int revenue;            /* total money from sales */
    int cogs;               /* total cost of sold goods */
    int gift_cost;          /* total cost of gifts */
    int next_batch_id;      /* ID for the next imported batch, starts at 1 */
} Store;

//--- Collection of Basic Functions (8) ---
//1. 
// Open a brand-new, empty shop. 
// No products, no money, the first box will be batch #1.
void store_init(Store *s); 

//2. 
// "Do we sell P001?" 
// Looks through the catalog and gives you that product,
// or "no such product" (NULL).
Product *find_product(Store *s, const char *pid);

// 3. 
// "Put this delivery on the right shelf." 
// If the product is already in the catalog, use it. 
// If not, create a new catalog entry (with no price yet) in the right alphabetical spot.
Product *get_or_create_product(Store *s, const char *pid, const char *name);

// 4. 
// A new box arrives: 
// Put it at the back of that product's queue of boxes.
void add_batch(Product *p, int id, int qty, int cost);

//5. 
// "How many units do we have in total?" 
// Adds up all the boxes.
int product_stock(const Product *p);

//6. 
// The oldest box is empty: 
// throw it away (free) so the next box becomes the front.
void remove_first_batch(Product *p);	

//7. 
//Close the shop: 
// throw away everything (free all memory).
void store_free(Store *s);

//8.
// Sell qty units, oldest box first (FIFO).
// Empty boxes are freed right away. Returns the total cost taken.
int take_stock(Product *p, int qty);

//--- Collection of Commands () ---
//1. IMPORT <file>
//Import:
// * Imports a stock file and creates products as needed.
// * New products have no price yet. 
void import_file(Store *s, const char *filename);

//2. PRICE <pid> <price>
// Sets or updates the selling price of a product. 
void set_price(Store *s, const char *pid, int price);

//3. QUERY <pid>
// Shows the price, stock and batches of a product.
void query_product(Store *s, const char *pid);

//4. REPORT
// Shows the stock value and the accumulated profit and loss. 
void print_report(Store *s);
#endif