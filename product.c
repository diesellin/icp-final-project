#include "product.h"
#include <stdlib.h>
#include <string.h>

Product *product_find(Product *head, const char *pid)
{
    Product *curr = head;
    while (curr != NULL) {
        int cmp = strcmp(curr->pid, pid);
        if (cmp == 0) {
            return curr;
        }
        if (cmp > 0) {
            return NULL; /* List is sorted in increasing ASCII order */
        }
        curr = curr->next;
    }
    return NULL;
}

Product *product_get_or_create(Product **head_ref, const char *pid, const char *name)
{
    Product *prev = NULL;
    Product *curr = *head_ref;

    while (curr != NULL) {
        int cmp = strcmp(curr->pid, pid);
        if (cmp == 0) {
            return curr;
        }
        if (cmp > 0) {
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    Product *node = (Product *)malloc(sizeof(Product));
    if (node == NULL) {
        exit(1);
    }
    strncpy(node->pid, pid, sizeof(node->pid) - 1);
    node->pid[sizeof(node->pid) - 1] = '\0';
    strncpy(node->name, name, sizeof(node->name) - 1);
    node->name[sizeof(node->name) - 1] = '\0';
    node->price = -1;
    node->total_stock = 0;
    node->head = NULL;
    node->tail = NULL;
    node->next = curr;

    if (prev == NULL) {
        *head_ref = node;
    } else {
        prev->next = node;
    }
    return node;
}

void product_add_batch(Product *p, int batch_id, int qty, int unit_cost)
{
    Batch *b = (Batch *)malloc(sizeof(Batch));
    if (b == NULL) {
        exit(1);
    }
    b->batch_id = batch_id;
    b->qty = qty;
    b->unit_cost = unit_cost;
    b->next = NULL;

    if (p->tail == NULL) {
        p->head = b;
    } else {
        p->tail->next = b;
    }
    p->tail = b;
    p->total_stock += qty;
}

int product_consume_fifo(Product *p, int qty)
{
    int cost = 0;
    int remaining = qty;

    while (remaining > 0 && p->head != NULL) {
        Batch *front = p->head;
        int take = (front->qty < remaining) ? front->qty : remaining;
        cost += take * front->unit_cost;
        front->qty -= take;
        p->total_stock -= take;
        remaining -= take;

        if (front->qty == 0) {
            p->head = front->next;
            if (p->head == NULL) {
                p->tail = NULL;
            }
            free(front);
        }
    }
    return cost;
}

int product_stock_value(const Product *p)
{
    int val = 0;
    const Batch *b = p->head;
    while (b != NULL) {
        val += b->qty * b->unit_cost;
        b = b->next;
    }
    return val;
}

void product_free_all(Product **head_ref)
{
    Product *curr = *head_ref;
    while (curr != NULL) {
        Product *next_prod = curr->next;
        Batch *b = curr->head;
        while (b != NULL) {
            Batch *next_batch = b->next;
            free(b);
            b = next_batch;
        }
        free(curr);
        curr = next_prod;
    }
    *head_ref = NULL;
}
