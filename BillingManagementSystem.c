#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

#define MAX_PRODUCTS   100
#define MAX_BILL_ITEMS  50
#define LOW_STOCK_WARN   5
#define RECEIPT_W       48
#define VAT_RATE        0.13f
#define STUDENT_DISC    0.10f
#define ELDERLY_DISC    0.15f
#define PRODUCTS_FILE   "products.dat"

typedef struct {
    int   id;
    char  name[50];
    float price;
    int   stock;
} Product;

typedef struct {
    int   prodIdx;
    char  name[50];
    int   qty;
    float unitPrice;
    float amount;
} BillItem;

Product p[MAX_PRODUCTS];
int     n            = 0;
int     billCounter  = 1000;

void clearBuf() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void getCurrentDateTime(char *buf) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, 30, "%d-%b-%Y  %I:%M %p", tm);
}

void rule(char ch) {
    int i;
    for (i = 0; i < RECEIPT_W; i++) putchar(ch);
    putchar('\n');
}

void centreStr(const char *s) {
    int len   = (int)strlen(s);
    int left  = (RECEIPT_W - len) / 2;
    int right = RECEIPT_W - len - left;
    int i;
    for (i = 0; i < left;  i++) putchar(' ');
    printf("%s", s);
    for (i = 0; i < right; i++) putchar(' ');
    putchar('\n');
}

void sectionHeader(const char *title) {
    printf("\n");
    rule('=');
    printf("  %s\n", title);
    rule('=');
}

void pause() {
    printf("\n  Press ENTER to continue...");
    clearBuf();
    getchar();
}

/* CHANGED: plain readInt — no master-exit on 0 */
int readInt(const char *prompt) {
    int val;
    char line[64];
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin)) {
            if (sscanf(line, "%d", &val) == 1) return val;
        }
        printf("  [!] Invalid input, please enter a number.\n");
    }
}

float readFloat(const char *prompt) {
    float val;
    char line[64];
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin)) {
            if (sscanf(line, "%f", &val) == 1 && val >= 0) return val;
        }
        printf("  [!] Invalid amount.\n");
    }
}

void readStr(const char *prompt, char *dest, int maxLen) {
    char line[128];
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin)) {
            int len = (int)strlen(line);
            while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r'
                                || line[len-1] == ' ')) {
                line[--len] = '\0';
            }
            if (len > 0) {
                strncpy(dest, line, maxLen - 1);
                dest[maxLen - 1] = '\0';
                return;
            }
        }
        printf("  [!] Field cannot be empty.\n");
    }
}

/* --- FILE HANDLING -------------------------------------------------------- */

void saveProducts() {
    FILE *fp = fopen(PRODUCTS_FILE, "w");
    if (!fp) {
        printf("  [!] Warning: Could not save products to '%s'.\n", PRODUCTS_FILE);
        return;
    }
    int i;
    for (i = 0; i < n; i++) {
        fprintf(fp, "%d,%s,%.2f,%d\n",
                p[i].id, p[i].name, p[i].price, p[i].stock);
    }
    fclose(fp);
}

int loadProducts() {
    FILE *fp = fopen(PRODUCTS_FILE, "r");
    if (!fp) return 0;

    char line[256];
    n = 0;
    while (n < MAX_PRODUCTS && fgets(line, sizeof(line), fp)) {
        int len = (int)strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r'))
            line[--len] = '\0';
        if (len == 0) continue;

        char *tok = strtok(line, ",");
        if (!tok) continue;
        p[n].id = atoi(tok);

        tok = strtok(NULL, ",");
        if (!tok) continue;

        char tokens[10][64];
        int  tc = 0;
        while (tok && tc < 10) {
            strncpy(tokens[tc++], tok, 63);
            tok = strtok(NULL, ",");
        }
        if (tc < 2) continue;
        int namePartCount = tc - 2;
        char nameBuf[200] = "";
        int k;
        for (k = 0; k < namePartCount; k++) {
            if (k > 0) strcat(nameBuf, ",");
            strcat(nameBuf, tokens[k]);
        }
        strncpy(p[n].name, nameBuf, 49);
        p[n].name[49] = '\0';
        p[n].price = (float)atof(tokens[tc - 2]);
        p[n].stock = atoi(tokens[tc - 1]);
        n++;
    }
    fclose(fp);
    return 1;
}

/* --------------------------------------------------------------------------- */

void checkLowStock() {
    int i, found = 0;
    for (i = 0; i < n; i++) {
        if (p[i].stock == 0) {
            if (!found) { printf("\n  [!] STOCK ALERTS:\n"); found = 1; }
            printf("      %-22s  *** OUT OF STOCK ***\n", p[i].name);
        } else if (p[i].stock <= LOW_STOCK_WARN) {
            if (!found) { printf("\n  [!] STOCK ALERTS:\n"); found = 1; }
            printf("      %-22s  Only %d left\n", p[i].name, p[i].stock);
        }
    }
}

void addProduct() {
    if (n >= MAX_PRODUCTS) {
        printf("  [!] Product limit reached!\n");
        return;
    }

    sectionHeader("ADD NEW PRODUCT");

    int id, i;
    while (1) {
        id = readInt("  Product ID      : ");
        int dup = 0;
        for (i = 0; i < n; i++) {
            if (p[i].id == id) { dup = 1; break; }
        }
        if (!dup) break;
        printf("  [!] ID %d already exists! Use 'Restock' to add stock.\n", id);
    }
    p[n].id = id;

    char tmpName[50];
    while (1) {
        readStr("  Product Name    : ", tmpName, 50);
        int dup = 0;
        for (i = 0; i < n; i++) {
            char a[50], b[50];
            int k;
            for (k = 0; tmpName[k]; k++) a[k] = tolower((unsigned char)tmpName[k]);
            a[k] = '\0';
            for (k = 0; p[i].name[k]; k++) b[k] = tolower((unsigned char)p[i].name[k]);
            b[k] = '\0';
            if (strcmp(a, b) == 0) { dup = 1; break; }
        }
        if (!dup) break;
        printf("  [!] Product '%s' already exists (ID: %d)."
               " Use 'Restock' instead.\n", tmpName, p[i].id);
    }
    strcpy(p[n].name, tmpName);

    float price;
    while (1) {
        price = readFloat("  Price  (Rs.)    : ");
        if (price > 0) break;
        printf("  [!] Price must be greater than 0.\n");
    }
    p[n].price = price;

    int stock;
    while (1) {
        stock = readInt("  Stock Quantity  : ");
        if (stock >= 0) break;
        printf("  [!] Stock cannot be negative.\n");
    }
    p[n].stock = stock;
    n++;

    saveProducts();
    printf("\n  [+] Product added successfully and saved to '%s'!\n", PRODUCTS_FILE);
    checkLowStock();
}

void restockProduct() {
    sectionHeader("RESTOCK PRODUCT");

    int id = readInt("  Enter Product ID : ");
    int i;
    for (i = 0; i < n; i++) {
        if (p[i].id == id) {
            printf("  Product  : %s\n", p[i].name);
            printf("  Current  : %d units\n", p[i].stock);
            int qty;
            while (1) {
                qty = readInt("  Add Qty  : ");
                if (qty > 0) break;
                printf("  [!] Must add at least 1 unit.\n");
            }
            p[i].stock += qty;
            saveProducts();
            printf("  [+] Stock updated! New stock: %d  (saved to '%s')\n",
                   p[i].stock, PRODUCTS_FILE);
            return;
        }
    }
    printf("  [!] Product ID %d not found.\n", id);
}

/* --- DELETE PRODUCT ------------------------------------------------------- */

void deleteProduct() {
    sectionHeader("DELETE PRODUCT");

    if (n == 0) { printf("  No products to delete.\n"); return; }

    int id = readInt("  Enter Product ID to delete : ");
    int i;
    for (i = 0; i < n; i++) {
        if (p[i].id == id) {
            printf("\n  Product  : %s\n", p[i].name);
            printf("  Price    : Rs. %.2f\n", p[i].price);
            printf("  Stock    : %d units\n", p[i].stock);

            char confirm[8];
            printf("\n  Are you sure you want to delete this product? (Y/N) : ");
            if (!fgets(confirm, sizeof(confirm), stdin)) return;
            if (toupper((unsigned char)confirm[0]) != 'Y') {
                printf("  [i] Delete cancelled.\n");
                return;
            }

            char deletedName[50];
            strcpy(deletedName, p[i].name);

            int j;
            for (j = i; j < n - 1; j++)
                p[j] = p[j + 1];
            n--;

            saveProducts();
            printf("  [-] '%s' deleted and file updated.\n", deletedName);
            return;
        }
    }
    printf("  [!] Product ID %d not found.\n", id);
}

/* --------------------------------------------------------------------------- */

void viewStock() {
    sectionHeader("CURRENT STOCK");

    if (n == 0) { printf("  No products in the system.\n"); return; }

    printf("  %-5s %-24s %8s %7s\n",
           "ID", "NAME", "PRICE", "STOCK");
    rule('-');

    int i;
    for (i = 0; i < n; i++) {
        char stk[16];
        if (p[i].stock == 0) strcpy(stk, "OUT");
        else                  sprintf(stk, "%d", p[i].stock);

        printf("  %-5d %-24s %8.2f %7s%s\n",
               p[i].id, p[i].name, p[i].price, stk,
               (p[i].stock > 0 && p[i].stock <= LOW_STOCK_WARN) ? " [LOW]" : "");
    }
    rule('-');
    printf("  Total Products : %d\n", n);
}

void searchProduct() {
    sectionHeader("SEARCH PRODUCT");

    int id = readInt("  Enter Product ID : ");
    int i;
    for (i = 0; i < n; i++) {
        if (p[i].id == id) {
            printf("\n  [*] PRODUCT FOUND\n");
            rule('-');
            printf("  ID       : %d\n",       p[i].id);
            printf("  Name     : %s\n",       p[i].name);
            printf("  Price    : Rs. %.2f\n", p[i].price);
            printf("  Stock    : %d\n",       p[i].stock);
            rule('-');
            return;
        }
    }
    printf("  [!] Product ID %d not found.\n", id);
}

void showCart(BillItem bill[], int billCount) {
    int i;
    if (billCount == 0) {
        printf("\n  (Cart is empty)\n");
        return;
    }
    printf("\n  %-3s %-20s %4s %9s %10s\n",
           "No.", "ITEM", "QTY", "PRICE", "AMOUNT");
    rule('-');
    for (i = 0; i < billCount; i++) {
        printf("  %-3d %-20s %4d %9.2f %10.2f\n",
               i + 1,
               bill[i].name,
               bill[i].qty,
               bill[i].unitPrice,
               bill[i].amount);
    }
    rule('-');
    float sub = 0;
    for (i = 0; i < billCount; i++) sub += bill[i].amount;
    printf("  %-3s %-20s %4s %9s %10.2f\n",
           "", "SUB-TOTAL", "", "", sub);
}

/* CHANGED: partial-fill + restock prompt inside createBill */
void createBill() {
    BillItem bill[MAX_BILL_ITEMS];
    int billCount = 0;

    int   i, j;
    float discRate = 0.0f;
    char  custType[20];
    char  dateStr[30];

    sectionHeader("CREATE BILL");

    printf("  Customer Type:\n");
    printf("    1. Regular\n");
    printf("    2. Student   (10%% discount)\n");
    printf("    3. Elderly   (15%% discount)\n");
    int ct;
    while (1) {
        ct = readInt("  Choice : ");
        if (ct >= 1 && ct <= 3) break;
        printf("  [!] Enter 1, 2 or 3.\n");
    }
    switch (ct) {
        case 2: discRate = STUDENT_DISC; strcpy(custType, "Student"); break;
        case 3: discRate = ELDERLY_DISC; strcpy(custType, "Elderly"); break;
        default: discRate = 0.0f;        strcpy(custType, "Regular"); break;
    }

    while (1) {
        showCart(bill, billCount);

        printf("\n  CART OPTIONS:\n");
        printf("    A - Add item\n");
        printf("    R - Remove item\n");
        printf("    D - Done (proceed to payment)\n");
        printf("    X - Cancel bill\n");

        char opt[8];
        printf("  Choice : ");
        if (!fgets(opt, sizeof(opt), stdin)) continue;
        char c = toupper((unsigned char)opt[0]);

        if (c == 'A') {
            int id = readInt("  Product ID : ");
            int found = 0;

            for (i = 0; i < n; i++) {
                if (p[i].id == id) {
                    found = 1;

                    if (p[i].stock == 0) {
                        printf("  [!] '%s' is OUT OF STOCK!\n", p[i].name);

                        /* --- RESTOCK PROMPT when fully out --- */
                        printf("  Would you like to restock '%s' now? (Y/N) : ", p[i].name);
                        char ans[8];
                        if (fgets(ans, sizeof(ans), stdin) &&
                            toupper((unsigned char)ans[0]) == 'Y') {
                            int addQty;
                            while (1) {
                                addQty = readInt("  Units to add to stock : ");
                                if (addQty > 0) break;
                                printf("  [!] Must be at least 1.\n");
                            }
                            p[i].stock += addQty;
                            saveProducts();
                            printf("  [+] Restocked! '%s' now has %d unit(s).\n",
                                   p[i].name, p[i].stock);
                            /* Fall through so the cashier can now add the item */
                        } else {
                            break;
                        }
                    }

                    int qty;
                    while (1) {
                        qty = readInt("  Quantity : ");
                        if (qty > 0) break;
                        printf("  [!] Quantity must be > 0.\n");
                    }

                    /* -------------------------------------------------------
                     * CHANGED: partial-fill logic
                     * If the requested qty exceeds current stock, sell whatever
                     * is available, then offer to restock the shortfall.
                     * ------------------------------------------------------- */
                    int toSell = qty;
                    if (qty > p[i].stock) {
                        int avail = p[i].stock;
                        printf("  [!] Only %d unit(s) of '%s' available.\n",
                               avail, p[i].name);

                        if (avail > 0) {
                            printf("  [i] Processing %d unit(s) now.\n", avail);
                            toSell = avail;
                        }

                        /* Offer to restock the shortfall */
                        int shortfall = qty - avail;
                        printf("  Restock %d more unit(s) of '%s'? (Y/N) : ",
                               shortfall, p[i].name);
                        char ans[8];
                        if (fgets(ans, sizeof(ans), stdin) &&
                            toupper((unsigned char)ans[0]) == 'Y') {
                            int addQty;
                            while (1) {
                                printf("  Units to add (need at least %d) : ",
                                       shortfall);
                                addQty = readInt("");
                                if (addQty > 0) break;
                                printf("  [!] Must be at least 1.\n");
                            }
                            p[i].stock += addQty;
                            saveProducts();
                            printf("  [+] Restocked! '%s' now has %d unit(s).\n",
                                   p[i].name, p[i].stock);

                            /* Can we now fill the original order? */
                            if (qty <= p[i].stock) {
                                toSell = qty;
                                printf("  [i] Full quantity of %d unit(s) will be billed.\n",
                                       toSell);
                            } else {
                                toSell = p[i].stock;
                                printf("  [i] Billing %d unit(s) (all available).\n",
                                       toSell);
                            }
                        } else {
                            /* User declined restock — sell only what's available */
                            if (avail == 0) break;   /* nothing to sell */
                            toSell = avail;
                            printf("  [i] Billing %d unit(s).\n", toSell);
                        }
                    }

                    /* Check for duplicate in cart */
                    int exist = -1;
                    for (j = 0; j < billCount; j++) {
                        if (bill[j].prodIdx == i) { exist = j; break; }
                    }

                    if (exist != -1) {
                        /* Item already in cart — add to it */
                        bill[exist].qty    += toSell;
                        bill[exist].amount += toSell * p[i].price;
                        p[i].stock         -= toSell;
                        printf("  [+] Quantity updated to %d.\n", bill[exist].qty);
                    } else {
                        if (billCount >= MAX_BILL_ITEMS) {
                            printf("  [!] Cart is full.\n");
                            break;
                        }
                        bill[billCount].prodIdx   = i;
                        strcpy(bill[billCount].name, p[i].name);
                        bill[billCount].qty        = toSell;
                        bill[billCount].unitPrice  = p[i].price;
                        bill[billCount].amount     = toSell * p[i].price;
                        billCount++;
                        p[i].stock -= toSell;
                        printf("  [+] Added to cart.\n");
                    }
                    break;
                }
            }
            if (!found) printf("  [!] Product ID %d not found.\n", id);

        } else if (c == 'R') {
            if (billCount == 0) {
                printf("  [!] Cart is empty.\n");
                continue;
            }
            showCart(bill, billCount);
            int slot;
            while (1) {
                slot = readInt("  Enter cart No. to remove : ");
                if (slot >= 1 && slot <= billCount) break;
                printf("  [!] Enter a number between 1 and %d.\n", billCount);
            }
            slot--;

            int pi = bill[slot].prodIdx;
            p[pi].stock += bill[slot].qty;
            printf("  [-] '%s' removed from cart.\n", bill[slot].name);

            for (j = slot; j < billCount - 1; j++)
                bill[j] = bill[j + 1];
            billCount--;

        } else if (c == 'D') {
            if (billCount == 0) {
                printf("  [!] Add at least one item before proceeding.\n");
                continue;
            }
            break;

        } else if (c == 'X') {
            for (i = 0; i < billCount; i++) {
                int pi = bill[i].prodIdx;
                p[pi].stock += bill[i].qty;
            }
            printf("  [!] Bill cancelled. All stock restored.\n");
            return;

        } else {
            printf("  [!] Invalid option.\n");
        }
    }

    float subTotal = 0.0f;
    for (i = 0; i < billCount; i++) subTotal += bill[i].amount;

    float discAmt   = subTotal * discRate;
    float afterDisc = subTotal - discAmt;
    float vatAmt    = afterDisc * VAT_RATE;
    float grandTotal = afterDisc + vatAmt;

    printf("\n  Grand Total : Rs. %.2f\n", grandTotal);
    float cashPaid;
    while (1) {
        cashPaid = readFloat("  Cash Paid   : Rs. ");
        if (cashPaid >= grandTotal) break;
        printf("  [!] Insufficient. Minimum Rs. %.2f required.\n", grandTotal);
    }
    float change = cashPaid - grandTotal;

    getCurrentDateTime(dateStr);
    billCounter++;

    printf("\n\n");
    rule('=');
    centreStr("SUNRISE GENERAL STORE");
    centreStr("Kathmandu, Bagmati Province, Nepal");
    rule('-');
    printf("  Bill No  : #%d\n", billCounter);
    printf("  Date     : %s\n", dateStr);
    printf("  Customer : %s\n", custType);
    rule('-');
    printf("  %-20s %4s %8s %9s\n", "DESCRIPTION", "QTY", "RATE", "AMOUNT");
    rule('-');

    for (i = 0; i < billCount; i++) {
        printf("  %-20s %4d %8.2f %9.2f\n",
               bill[i].name,
               bill[i].qty,
               bill[i].unitPrice,
               bill[i].amount);
    }

    rule('-');
    printf("  %-34s %9.2f\n", "Sub-Total (Rs.)", subTotal);

    if (discAmt > 0.0f) {
        char discLabel[40];
        sprintf(discLabel, "Discount (%s %.0f%%)",
                custType, discRate * 100);
        printf("  %-34s %9.2f\n", discLabel, -discAmt);
    }

    printf("  %-34s %9.2f\n", "Taxable Amount (Rs.)", afterDisc);
    printf("  %-34s %9.2f\n", "VAT @ 13% (Rs.)",     vatAmt);
    rule('=');
    printf("  %-34s %9.2f\n", "TOTAL PAYABLE (Rs.)",  grandTotal);
    rule('=');
    printf("  %-34s %9.2f\n", "Cash Tendered (Rs.)",  cashPaid);
    printf("  %-34s %9.2f\n", "Change (Rs.)",          change);
    rule('-');
    centreStr("Items: Thank you for shopping with us!");
    centreStr("Exchange within 7 days with receipt.");

    {
        char footLine[RECEIPT_W + 2];
        sprintf(footLine, "Bill #%d  |  Cashier: POS-1", billCounter);
        centreStr(footLine);
    }

    rule('=');
    checkLowStock();
}

void loadDefaultProducts() {
    struct { int id; char name[50]; float price; int stock; } d[] = {
        {101, "Rice (5kg)",            550.00, 50},
        {102, "Rice (1kg)",            115.00, 80},
        {103, "Wheat Flour (5kg)",     380.00, 40},
        {104, "Beaten Rice (Chiura)",   90.00, 60},
        {105, "Lentils Dal (1kg)",     180.00, 50},
        {106, "Cooking Oil (1L)",      250.00, 40},
        {107, "Mustard Oil (1L)",      280.00, 35},
        {108, "Sugar (1kg)",           100.00, 60},
        {109, "Salt (1kg)",             30.00, 70},
        {110, "Turmeric Powder (100g)", 60.00, 45},
        {111, "Cumin Seeds (100g)",     80.00, 40},
        {112, "Coriander Powder (100g)",55.00, 40},
        {113, "Red Chilli Powder (100g)",70.00, 40},
        {114, "Garam Masala (50g)",     90.00, 35},
        {115, "Tea Leaves (250g)",     180.00, 50},
        {116, "Milk (1L)",             120.00, 30},
        {117, "Butter (100g)",         130.00, 25},
        {118, "Cheese (200g)",         280.00, 20},
        {119, "Eggs (12pcs)",          200.00, 40},
        {120, "Curd / Yogurt (500g)",  110.00, 25},
        {121, "Bread (Large)",          80.00, 30},
        {122, "Instant Noodles (5pk)", 130.00, 60},
        {123, "Biscuits (Parle-G)",     20.00,100},
        {124, "Puffed Rice (Muri 200g)",50.00, 50},
        {125, "Oats (500g)",           220.00, 30},
        {126, "Coca-Cola (1.5L)",      150.00, 40},
        {127, "Mineral Water (1L)",     30.00, 80},
        {128, "Orange Juice (1L)",     160.00, 25},
        {129, "Coffee Powder (100g)",  350.00, 20},
        {130, "Horlicks (500g)",       650.00, 15},
        {131, "Tomato (1kg)",           80.00, 40},
        {132, "Potato (1kg)",           60.00, 60},
        {133, "Onion (1kg)",            70.00, 60},
        {134, "Garlic (250g)",          80.00, 45},
        {135, "Ginger (250g)",          60.00, 45},
        {136, "Soap (Lux)",             70.00, 50},
        {137, "Shampoo (200ml)",       300.00, 25},
        {138, "Toothpaste (150g)",     180.00, 30},
        {139, "Toothbrush",             60.00, 40},
        {140, "Shaving Cream (70g)",   150.00, 20},
        {141, "Washing Powder (1kg)",  250.00, 35},
        {142, "Dishwash Bar",           50.00, 50},
        {143, "Floor Cleaner (500ml)", 180.00, 25},
        {144, "Toilet Paper (4 rolls)",160.00, 30},
        {145, "Matchbox (10pk)",        50.00, 60},
        {146, "Chips (Lays 26g)",       30.00, 80},
        {147, "Chocolate (Dairy Milk)", 50.00, 60},
        {148, "Honey (250g)",          350.00, 20},
        {149, "Jam (Strawberry 200g)", 220.00, 25},
        {150, "Candles (10pk)",         80.00, 40},
    };

    int len = (int)(sizeof(d) / sizeof(d[0])), k;
    for (k = 0; k < len; k++) {
        p[n].id    = d[k].id;
        strcpy(p[n].name, d[k].name);
        p[n].price = d[k].price;
        p[n].stock = d[k].stock;
        n++;
    }

    saveProducts();
    printf("  [i] Default products saved to '%s'.\n", PRODUCTS_FILE);
}

int main() {
    int choice;

    if (loadProducts()) {
        printf("  [i] Products loaded from '%s' (%d items).\n", PRODUCTS_FILE, n);
    } else {
        printf("  [i] No product file found. Loading defaults...\n");
        loadDefaultProducts();
    }

    while (1) {
        printf("\n");
        rule('=');
        centreStr("SHOP MANAGEMENT SYSTEM");
        rule('=');
        printf("   1. Add New Product\n");
        printf("   2. Restock Existing Product\n");
        printf("   3. View Stock\n");
        printf("   4. Search Product\n");
        printf("   5. Create Bill\n");
        printf("   6. Delete Product\n");
        printf("   7. Exit\n");
        rule('=');

        choice = readInt("   Enter Choice : ");

        switch (choice) {
            case 1: addProduct();     break;
            case 2: restockProduct(); break;
            case 3: viewStock();      break;
            case 4: searchProduct();  break;
            case 5: createBill();     break;
            case 6: deleteProduct();  break;
            case 7:
                printf("\n  Thank you! Goodbye.\n\n");
                return 0;
            default:
                printf("  [!] Invalid choice. Enter 1-7.\n");
        }

        pause();
    }
    return 0;
}
