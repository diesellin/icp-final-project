#include "store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void store_init(Store *s)
{
    s->products = NULL;
    s->carts = NULL;
    s->promo.active = 0;
    s->promo.pid_a[0] = '\0';
    s->promo.min_qty_a = 0;
    s->promo.pid_b[0] = '\0';
    s->promo.discount_p = 100;
    s->next_batch_id = 1;
    s->revenue = 0;
    s->cogs = 0;
    s->gift_cost = 0;
}

void store_cleanup(Store *s)
{
    product_free_all(&s->products);
    cart_free_all(&s->carts);
}

static void strip_newline(char *line)
{
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}

void store_import(Store *s, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    char line[256];
    int imported = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        strip_newline(line);
        if (line[0] == '\0') {
            continue;
        }

        char *sep1 = strstr(line, "###");
        if (sep1 == NULL) continue;
        char *sep2 = strstr(sep1 + 3, "@@@");
        if (sep2 == NULL) continue;
        char *sep3 = strstr(sep2 + 3, "&&&");
        if (sep3 == NULL) continue;

        *sep1 = '\0';
        *sep2 = '\0';
        *sep3 = '\0';

        const char *pid = line;
        const char *name = sep1 + 3;
        int qty = atoi(sep2 + 3);
        int unit_cost = atoi(sep3 + 3);

        Product *p = product_get_or_create(&s->products, pid, name);
        product_add_batch(p, s->next_batch_id++, qty, unit_cost);
        imported++;
    }

    fclose(fp);
    printf("OK IMPORT %d\n", imported);
}

void store_price(Store *s, const char *pid, int price)
{
    Product *p = product_find(s->products, pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    p->price = price;
    printf("OK PRICE %s %d\n", pid, price);
}

void store_promo(Store *s, const char *pid_a, int min_qty_a, const char *pid_b, int discount_p)
{
    s->promo.active = 1;
    strncpy(s->promo.pid_a, pid_a, sizeof(s->promo.pid_a) - 1);
    s->promo.pid_a[sizeof(s->promo.pid_a) - 1] = '\0';
    s->promo.min_qty_a = min_qty_a;
    strncpy(s->promo.pid_b, pid_b, sizeof(s->promo.pid_b) - 1);
    s->promo.pid_b[sizeof(s->promo.pid_b) - 1] = '\0';
    s->promo.discount_p = discount_p;
    printf("OK PROMO\n");
}

void store_query(const Store *s, const char *pid)
{
    Product *p = product_find(s->products, pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    if (p->price == -1) {
        printf("QUERY %s %s price=none stock=%d\n", p->pid, p->name, p->total_stock);
    } else {
        printf("QUERY %s %s price=%d stock=%d\n", p->pid, p->name, p->price, p->total_stock);
    }

    const Batch *b = p->head;
    while (b != NULL) {
        printf("  #%d qty=%d cost=%d\n", b->batch_id, b->qty, b->unit_cost);
        b = b->next;
    }
}

void store_report(const Store *s)
{
    printf("REPORT\n");
    const Product *p = s->products;
    while (p != NULL) {
        if (p->total_stock > 0) {
            int val = product_stock_value(p);
            printf("  %s stock=%d value=%d\n", p->pid, p->total_stock, val);
        }
        p = p->next;
    }
    int profit = s->revenue - s->cogs - s->gift_cost;
    printf("REVENUE %d\n", s->revenue);
    printf("COGS %d\n", s->cogs);
    printf("GIFTCOST %d\n", s->gift_cost);
    printf("PROFIT %d\n", profit);
}

void store_cart(Store *s, const char *cid)
{
    cart_create(&s->carts, cid);
    printf("OK CART %s\n", cid);
}

void store_add(Store *s, const char *cid, const char *pid, int qty)
{
    /* Section 3.2: ADD checks the cart before the product. */
    Cart *c = cart_find(s->carts, cid);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    Product *p = product_find(s->products, pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    int total_qty = cart_add_item(c, pid, qty);
    printf("OK ADD %s %s %d\n", cid, pid, total_qty);
}

void store_checkout(Store *s, const char *cid)
{
    Cart *c = cart_find(s->carts, cid);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    /* Step 1: Check items in product ID order (CartItem list is already sorted).
     * For each item, check that it has a price, then that there is enough stock. */
    CartItem *item = c->items;
    while (item != NULL) {
        Product *p = product_find(s->products, item->pid);
        if (p == NULL || p->price == -1) {
            printf("ERR NO_PRICE\n");
            cart_remove(&s->carts, cid); /* Cart is closed even on failure */
            return;
        }
        if (p->total_stock < item->qty) {
            printf("ERR INSUFFICIENT %s\n", item->pid);
            cart_remove(&s->carts, cid); /* Cart is closed even on failure */
            return;
        }
        item = item->next;
    }

    /* Check if the current promotion applies to this cart */
    int promo_applies = 0;
    if (s->promo.active && cart_get_qty(c, s->promo.pid_a) >= s->promo.min_qty_a) {
        promo_applies = 1;
    }

    /* Step 2 & 3: Price and Take stock (FIFO) */
    printf("RECEIPT %s\n", cid);
    int total = 0;
    int cost = 0;

    item = c->items;
    while (item != NULL) {
        Product *p = product_find(s->products, item->pid);
        int is_discounted = (promo_applies && strcmp(p->pid, s->promo.pid_b) == 0);
        int P = is_discounted ? s->promo.discount_p : 100;
        int subtotal = (p->price * item->qty * P + 50) / 100;

        if (is_discounted) {
            printf("  %s x%d @%d *%d%% = %d\n", p->pid, item->qty, p->price, P, subtotal);
        } else {
            printf("  %s x%d @%d = %d\n", p->pid, item->qty, p->price, subtotal);
        }

        total += subtotal;
        cost += product_consume_fifo(p, item->qty);
        item = item->next;
    }

    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    /* Step 4: Gifts
     * 1 gift per full 1,000 dollars of TOTAL.
     * Choose each gift again among products with a price and stock:
     * smallest (price - unit_cost of its oldest batch) wins; on a tie, smallest ID wins. */
    int gifts_earned = total / 1000;
    int gifts_given = 0;
    int current_gift_cost = 0;

    for (int g = 0; g < gifts_earned; ++g) {
        Product *best_p = NULL;
        int min_diff = 0;

        Product *p = s->products;
        while (p != NULL) {
            if (p->price != -1 && p->total_stock > 0 && p->head != NULL) {
                int diff = p->price - p->head->unit_cost;
                if (best_p == NULL || diff < min_diff) {
                    best_p = p;
                    min_diff = diff;
                }
            }
            p = p->next;
        }

        if (best_p == NULL) {
            break; /* No eligible product left */
        }

        int unit_cost = product_consume_fifo(best_p, 1);
        printf("GIFT %s @%d\n", best_p->pid, unit_cost);
        current_gift_cost += unit_cost;
        gifts_given++;
    }

    if (gifts_given == 0) {
        printf("GIFT none\n");
    }
    if (gifts_given < gifts_earned) {
        printf("GIFT_SHORT %d\n", gifts_earned - gifts_given);
    }

    /* Step 5: Totals */
    int profit = total - cost - current_gift_cost;
    printf("PROFIT %d\n", profit);

    s->revenue += total;
    s->cogs += cost;
    s->gift_cost += current_gift_cost;

    /* Close and free the cart */
    cart_remove(&s->carts, cid);
}

void store_save(const Store *s, const char *filename)
{
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    int product_count = 0;
    int batch_count = 0;
    for (const Product *p = s->products; p != NULL; p = p->next) {
        product_count++;
        for (const Batch *b = p->head; b != NULL; b = b->next) {
            batch_count++;
        }
    }

    /* 1. NEXT_BATCH */
    fprintf(fp, "NEXT_BATCH %d\n", s->next_batch_id);

    /* 2. PRODUCTS */
    fprintf(fp, "PRODUCTS %d\n", product_count);
    for (const Product *p = s->products; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->pid, p->price);
        fprintf(fp, "%s\n", p->name);
    }

    /* 3. PROMO */
    if (s->promo.active) {
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n",
                s->promo.pid_a, s->promo.min_qty_a,
                s->promo.pid_b, s->promo.discount_p);
    } else {
        fprintf(fp, "PROMO 0\n");
    }

    /* 4. TOTALS */
    fprintf(fp, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);

    /* 5. BATCHES */
    fprintf(fp, "BATCHES %d\n", batch_count);
    for (const Product *p = s->products; p != NULL; p = p->next) {
        for (const Batch *b = p->head; b != NULL; b = b->next) {
            fprintf(fp, "%s %d %d %d\n", p->pid, b->batch_id, b->qty, b->unit_cost);
        }
    }

    fclose(fp);
    printf("OK SAVE\n");
}

void store_load(Store *s, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    /* Clear existing store data and close all carts */
    store_cleanup(s);
    store_init(s);

    char line[256];

    /* 1. NEXT_BATCH <next_batch_id> */
    if (fgets(line, sizeof(line), fp) != NULL) {
        sscanf(line, "%*s %d", &s->next_batch_id);
    }

    /* 2. PRODUCTS <product_count> */
    int product_count = 0;
    if (fgets(line, sizeof(line), fp) != NULL) {
        sscanf(line, "%*s %d", &product_count);
    }
    for (int i = 0; i < product_count; ++i) {
        char pid[16];
        int price = -1;
        char name_line[256];
        if (fgets(line, sizeof(line), fp) == NULL) break;
        if (sscanf(line, "%15s %d", pid, &price) != 2) break;
        if (fgets(name_line, sizeof(name_line), fp) == NULL) break;
        strip_newline(name_line);

        Product *p = product_get_or_create(&s->products, pid, name_line);
        p->price = price;
    }

    /* 3. PROMO <promo_count> */
    int promo_count = 0;
    if (fgets(line, sizeof(line), fp) != NULL) {
        sscanf(line, "%*s %d", &promo_count);
    }
    if (promo_count == 1) {
        if (fgets(line, sizeof(line), fp) != NULL) {
            if (sscanf(line, "%15s %d %15s %d",
                       s->promo.pid_a, &s->promo.min_qty_a,
                       s->promo.pid_b, &s->promo.discount_p) == 4) {
                s->promo.active = 1;
            }
        }
    }

    /* 4. TOTALS <revenue> <cogs> <gift_cost> */
    if (fgets(line, sizeof(line), fp) != NULL) {
        sscanf(line, "%*s %d %d %d", &s->revenue, &s->cogs, &s->gift_cost);
    }

    /* 5. BATCHES <batch_count> */
    int batch_count = 0;
    if (fgets(line, sizeof(line), fp) != NULL) {
        sscanf(line, "%*s %d", &batch_count);
    }
    for (int i = 0; i < batch_count; ++i) {
        char pid[16];
        int batch_id = 0, qty = 0, unit_cost = 0;
        if (fgets(line, sizeof(line), fp) == NULL) break;
        if (sscanf(line, "%15s %d %d %d", pid, &batch_id, &qty, &unit_cost) == 4) {
            Product *p = product_find(s->products, pid);
            if (p != NULL) {
                product_add_batch(p, batch_id, qty, unit_cost);
            }
        }
    }

    fclose(fp);
    printf("OK LOAD\n");
}

void store_quit(Store *s)
{
    store_cleanup(s);
    printf("BYE\n");
}
