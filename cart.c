#include "cart.h"
#include <stdlib.h>
#include <string.h>

Cart *cart_find(Cart *head, const char *cid)
{
    Cart *curr = head;
    while (curr != NULL) {
        if (strcmp(curr->cid, cid) == 0) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

Cart *cart_create(Cart **head_ref, const char *cid)
{
    Cart *c = (Cart *)malloc(sizeof(Cart));
    if (c == NULL) {
        exit(1);
    }
    strncpy(c->cid, cid, sizeof(c->cid) - 1);
    c->cid[sizeof(c->cid) - 1] = '\0';
    c->items = NULL;
    c->next = *head_ref;
    *head_ref = c;
    return c;
}

int cart_add_item(Cart *c, const char *pid, int qty)
{
    CartItem *prev = NULL;
    CartItem *curr = c->items;

    while (curr != NULL) {
        int cmp = strcmp(curr->pid, pid);
        if (cmp == 0) {
            curr->qty += qty;
            return curr->qty;
        }
        if (cmp > 0) {
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    CartItem *node = (CartItem *)malloc(sizeof(CartItem));
    if (node == NULL) {
        exit(1);
    }
    strncpy(node->pid, pid, sizeof(node->pid) - 1);
    node->pid[sizeof(node->pid) - 1] = '\0';
    node->qty = qty;
    node->next = curr;

    if (prev == NULL) {
        c->items = node;
    } else {
        prev->next = node;
    }
    return node->qty;
}

int cart_get_qty(const Cart *c, const char *pid)
{
    const CartItem *curr = c->items;
    while (curr != NULL) {
        int cmp = strcmp(curr->pid, pid);
        if (cmp == 0) {
            return curr->qty;
        }
        if (cmp > 0) {
            return 0;
        }
        curr = curr->next;
    }
    return 0;
}

static void free_cart_items(CartItem *head)
{
    while (head != NULL) {
        CartItem *next = head->next;
        free(head);
        head = next;
    }
}

void cart_remove(Cart **head_ref, const char *cid)
{
    Cart *prev = NULL;
    Cart *curr = *head_ref;

    while (curr != NULL) {
        if (strcmp(curr->cid, cid) == 0) {
            if (prev == NULL) {
                *head_ref = curr->next;
            } else {
                prev->next = curr->next;
            }
            free_cart_items(curr->items);
            free(curr);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

void cart_free_all(Cart **head_ref)
{
    Cart *curr = *head_ref;
    while (curr != NULL) {
        Cart *next = curr->next;
        free_cart_items(curr->items);
        free(curr);
        curr = next;
    }
    *head_ref = NULL;
}
