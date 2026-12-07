#include "store.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    Store store;
    store_init(&store);

    char line[256];
    while (fgets(line, sizeof(line), stdin) != NULL) {
        char cmd[32];
        if (sscanf(line, "%31s", cmd) != 1) {
            continue;
        }

        if (strcmp(cmd, "IMPORT") == 0) {
            char filename[128];
            if (sscanf(line, "%*s %127s", filename) == 1) {
                store_import(&store, filename);
            }
        } else if (strcmp(cmd, "PRICE") == 0) {
            char pid[16];
            int price = 0;
            if (sscanf(line, "%*s %15s %d", pid, &price) == 2) {
                store_price(&store, pid, price);
            }
        } else if (strcmp(cmd, "PROMO") == 0) {
            char pid_a[16], pid_b[16];
            int n = 0, p = 0;
            if (sscanf(line, "%*s %15s %d %15s %d", pid_a, &n, pid_b, &p) == 4) {
                store_promo(&store, pid_a, n, pid_b, p);
            }
        } else if (strcmp(cmd, "CART") == 0) {
            char cid[16];
            if (sscanf(line, "%*s %15s", cid) == 1) {
                store_cart(&store, cid);
            }
        } else if (strcmp(cmd, "ADD") == 0) {
            char cid[16], pid[16];
            int qty = 0;
            if (sscanf(line, "%*s %15s %15s %d", cid, pid, &qty) == 3) {
                store_add(&store, cid, pid, qty);
            }
        } else if (strcmp(cmd, "CHECKOUT") == 0) {
            char cid[16];
            if (sscanf(line, "%*s %15s", cid) == 1) {
                store_checkout(&store, cid);
            }
        } else if (strcmp(cmd, "QUERY") == 0) {
            char pid[16];
            if (sscanf(line, "%*s %15s", pid) == 1) {
                store_query(&store, pid);
            }
        } else if (strcmp(cmd, "REPORT") == 0) {
            store_report(&store);
        } else if (strcmp(cmd, "SAVE") == 0) {
            char filename[128];
            if (sscanf(line, "%*s %127s", filename) == 1) {
                store_save(&store, filename);
            }
        } else if (strcmp(cmd, "LOAD") == 0) {
            char filename[128];
            if (sscanf(line, "%*s %127s", filename) == 1) {
                store_load(&store, filename);
            }
        } else if (strcmp(cmd, "QUIT") == 0) {
            store_quit(&store);
            break;
        }
    }

    return 0;
}
