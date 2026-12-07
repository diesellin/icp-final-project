#ifndef STORE_H
#define STORE_H

#include "product.h"
#include "cart.h"

typedef struct Promo {
    int active;         /* 0: no promotion, 1: active promotion */
    char pid_a[16];     /* condition product A */
    int min_qty_a;      /* minimum quantity N of A (1..100) */
    char pid_b[16];     /* discounted product B */
    int discount_p;     /* discount percentage P of original price (1..99) */
} Promo;

typedef struct Store {
    Product *products;
    Cart *carts;
    Promo promo;
    int next_batch_id;
    int revenue;
    int cogs;
    int gift_cost;
} Store;

/* Initialize store state to empty defaults. */
void store_init(Store *s);

/* Free all dynamically allocated memory in the store. */
void store_cleanup(Store *s);

/* Phase 1 commands */
void store_import(Store *s, const char *filename);
void store_price(Store *s, const char *pid, int price);
void store_query(const Store *s, const char *pid);
void store_report(const Store *s);
void store_quit(Store *s);

/* Phase 2 commands */
void store_cart(Store *s, const char *cid);
void store_add(Store *s, const char *cid, const char *pid, int qty);
void store_checkout(Store *s, const char *cid);

/* Phase 3 commands */
void store_promo(Store *s, const char *pid_a, int min_qty_a, const char *pid_b, int discount_p);

/* Phase 4 commands */
void store_save(const Store *s, const char *filename);
void store_load(Store *s, const char *filename);

#endif /* STORE_H */
