#ifndef PRODUCT_H
#define PRODUCT_H

typedef struct Batch {
    int batch_id;
    int qty;
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char pid[16];
    char name[32];
    int price;          /* -1 when no price is set */
    int total_stock;    /* cached sum of batch quantities */
    Batch *head;        /* oldest batch (FIFO front) */
    Batch *tail;        /* newest batch (FIFO back) */
    struct Product *next;
} Product;

/* Find a product by pid in the ASCII-sorted linked list, or NULL if not found. */
Product *product_find(Product *head, const char *pid);

/* Find an existing product by pid, or create and insert it in ASCII order. */
Product *product_get_or_create(Product **head_ref, const char *pid, const char *name);

/* Append a new batch to the end (tail) of a product's FIFO batch queue in O(1). */
void product_add_batch(Product *p, int batch_id, int qty, int unit_cost);

/* Consume qty units from the oldest batches (FIFO), freeing empty batches immediately.
 * Returns the total cost of the consumed units. */
int product_consume_fifo(Product *p, int qty);

/* Compute the total stock value (sum of qty * unit_cost) across remaining batches. */
int product_stock_value(const Product *p);

/* Free all batches of all products and all product nodes; sets *head_ref to NULL. */
void product_free_all(Product **head_ref);

#endif /* PRODUCT_H */
