#ifndef CART_H
#define CART_H

typedef struct CartItem {
    char pid[16];
    int qty;
    struct CartItem *next;
} CartItem;

typedef struct Cart {
    char cid[16];
    CartItem *items;        /* Sorted in increasing ASCII order of pid */
    struct Cart *next;
} Cart;

/* Find an open cart by cid, or NULL if it does not exist / is closed. */
Cart *cart_find(Cart *head, const char *cid);

/* Create a new empty cart and prepend it to the open cart list. */
Cart *cart_create(Cart **head_ref, const char *cid);

/* Add qty of pid to the cart (maintaining ASCII order of pid).
 * Returns the new accumulated quantity of pid in this cart. */
int cart_add_item(Cart *c, const char *pid, int qty);

/* Find the quantity of a specific product pid in the cart, or 0 if not present. */
int cart_get_qty(const Cart *c, const char *pid);

/* Close (remove and free) a single cart by cid. */
void cart_remove(Cart **head_ref, const char *cid);

/* Close (remove and free) all open carts. */
void cart_free_all(Cart **head_ref);

#endif /* CART_H */
