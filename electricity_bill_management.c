/*
 * Electricity Bill Management System
 * C Programming Mini Project (U25RCSG01)
 * KPR Institute of Engineering and Technology
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#define DATA_FILE "consumers.dat"
#define NAME_LEN 60
#define ADDRESS_LEN 100
#define MAX_CONSUMER 999999999
#define MAX_UNITS 100000.0
#define SLAB_COUNT 4
#define FIXED_CHARGE 50.00
#define TAX_RATE 0.05
static const double slab_limit[SLAB_COUNT] = { 100.0, 200.0, 500.0, MAX_UNITS };
static const double slab_rate[SLAB_COUNT]  = { 1.50, 2.50, 4.00, 6.00 };

typedef struct {
    int consumer_no;
    char name[NAME_LEN];
    char address[ADDRESS_LEN];
    double units;
} Consumer;

typedef struct {
    Consumer *items;
    size_t count;
    size_t capacity;
} ConsumerList;

typedef enum { BY_NUMBER = 1, BY_NAME = 2 } KeyType;
typedef struct {
    KeyType type;
    union {
        int consumer_no;
        char name[NAME_LEN];
    } value;
} SearchKey;

typedef struct {
    double energy;
    double fixed;
    double tax;
    double total;
} Bill;

static void read_line(const char *prompt, char *buffer, size_t size) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        clearerr(stdin);
        return;
    }
    char *newline = strchr(buffer, '\n');
    if (newline != NULL) {
        *newline = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
}

static int read_int(const char *prompt, int min, int max) {
    char buffer[64];
    for (;;) {
        char *end;
        long value;
        read_line(prompt, buffer, sizeof buffer);
        errno = 0;
        value = strtol(buffer, &end, 10);
        if (end != buffer && *end == '\0' && errno == 0 &&
            value >= min && value <= max) {
            return (int)value;
        }
        printf("Invalid input. Enter a whole number from %d to %d.\n", min, max);
    }
}

static double read_units(const char *prompt) {
    char buffer[64];
    for (;;) {
        char *end;
        double value;
        read_line(prompt, buffer, sizeof buffer);
        errno = 0;
        value = strtod(buffer, &end);
        if (end != buffer && *end == '\0' && errno == 0 &&
            value >= 0.0 && value <= MAX_UNITS) {
            return value;
        }
        printf("Invalid units. Enter a value from 0 to %.0f.\n", MAX_UNITS);
    }
}

static void read_text(const char *prompt, char *buffer, size_t size) {
    read_line(prompt, buffer, size);
    while (buffer[0] == '\0') {
        printf("This field cannot be empty.\n");
        read_line(prompt, buffer, size);
    }
}

static void init_list(ConsumerList *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

static int reserve_list(ConsumerList *list, size_t needed) {
    size_t new_capacity;
    Consumer *temp;
    if (needed <= list->capacity) return 1;
    new_capacity = (list->capacity == 0) ? 4 : list->capacity;
    while (new_capacity < needed) new_capacity *= 2;
    temp = realloc(list->items, new_capacity * sizeof *temp);
    if (temp == NULL) {
        printf("Memory allocation failed.\n");
        return 0;
    }
    list->items = temp;
    list->capacity = new_capacity;
    return 1;
}

static int find_index(const ConsumerList *list, int consumer_no) {
    size_t i;
    for (i = 0; i < list->count; ++i) {
        if (list->items[i].consumer_no == consumer_no) return (int)i;
    }
    return -1;
}

static int contains_ignore_case(const char *text, const char *part) {
    char a[NAME_LEN], b[NAME_LEN];
    size_t i;
    strncpy(a, text, NAME_LEN - 1); a[NAME_LEN - 1] = '\0';
    strncpy(b, part, NAME_LEN - 1); b[NAME_LEN - 1] = '\0';
    for (i = 0; a[i] != '\0'; ++i) a[i] = (char)tolower((unsigned char)a[i]);
    for (i = 0; b[i] != '\0'; ++i) b[i] = (char)tolower((unsigned char)b[i]);
    return strstr(a, b) != NULL;
}

static double slab_charge(double units, int index) {
    double lower = (index == 0) ? 0.0 : slab_limit[index - 1];
    double upper = slab_limit[index];
    double in_slab;
    if (index >= SLAB_COUNT || units <= lower) return 0.0;
    in_slab = ((units < upper) ? units : upper) - lower;
    return in_slab * slab_rate[index] + slab_charge(units, index + 1);
}

static double energy_charge(double units) {
    return slab_charge(units, 0);
}

static Bill calculate_bill(double units) {
    Bill bill;
    bill.energy = energy_charge(units);
    bill.fixed = FIXED_CHARGE;
    bill.tax = (bill.energy + bill.fixed) * TAX_RATE;
    bill.total = bill.energy + bill.fixed + bill.tax;
    return bill;
}

static int save_records(const ConsumerList *list) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) {
        printf("Could not open %s for writing.\n", DATA_FILE);
        return 0;
    }
    if (fwrite(&list->count, sizeof list->count, 1, fp) != 1 ||
        (list->count > 0 &&
         fwrite(list->items, sizeof *list->items, list->count, fp) != list->count)) {
        printf("Error while writing records.\n");
        fclose(fp);
        return 0;
    }
    if (fclose(fp) != 0) {
        printf("Error while closing the data file.\n");
        return 0;
    }
    return 1;
}

static void load_records(ConsumerList *list) {
    size_t count;
    FILE *fp = fopen(DATA_FILE, "rb");
    if (fp == NULL) {
        printf("Loaded 0 consumer record(s).\n");
        return;
    }
    if (fread(&count, sizeof count, 1, fp) == 1 && reserve_list(list, count)) {
        if (fread(list->items, sizeof *list->items, count, fp) == count) {
            list->count = count;
        } else {
            printf("Data file is incomplete. Starting with an empty list.\n");
        }
    }
    fclose(fp);
    printf("Loaded %zu consumer record(s).\n", list->count);
}static void print_bill(const Consumer *c) {
    static int bills_printed = 0;
    Bill bill = calculate_bill(c->units);
    ++bills_printed;
    printf("\n----------- ELECTRICITY BILL -----------\n");
    printf("Bill serial (this session): %d\n", bills_printed);
    printf("Consumer number : %d\n", c->consumer_no);
    printf("Name            : %s\n", c->name);
    printf("Address         : %s\n", c->address);
    printf("Units consumed  : %.2f\n", c->units);
    printf("Energy charge   : %10.2f\n", bill.energy);
    printf("Fixed charge    : %10.2f\n", bill.fixed);
    printf("Tax (5%%)        : %10.2f\n", bill.tax);
    printf("----------------------------------------\n");
    printf("TOTAL BILL      : %10.2f\n", bill.total);
    printf("----------------------------------------\n");
}

static void add_consumer(ConsumerList *list) {
    Consumer c;
    printf("\n--- Add Consumer ---\n");
    c.consumer_no = read_int("Consumer number: ", 1, MAX_CONSUMER);
    if (find_index(list, c.consumer_no) >= 0) {
        printf("A consumer with this number already exists.\n");
        return;
    }
    read_text("Consumer name: ", c.name, sizeof c.name);
    read_text("Address: ", c.address, sizeof c.address);
    c.units = read_units("Units consumed: ");
    if (!reserve_list(list, list->count + 1)) return;
    list->items[list->count++] = c;
    if (save_records(list)) printf("Consumer added and saved.\n");
}

static void display_all(const ConsumerList *list) {
    const Consumer *p;
    const Consumer *end = list->items + list->count;
    if (list->count == 0) {
        printf("\nNo consumer records available.\n");
        return;
    }
    printf("\n%-12s %-20s %-16s %10s %12s\n", "Cons. No.", "Name", "Address", "Units", "Bill Amt");
    printf("------------------------------------------------------------------------\n");
    for (p = list->items; p < end; ++p) {
        printf("%-12d %-20.20s %-16.16s %10.2f %12.2f\n",
               p->consumer_no, p->name, p->address, p->units,
               calculate_bill(p->units).total);
    }
}

static void search_consumer(const ConsumerList *list) {
    SearchKey key;
    size_t i;
    int found = 0;
    printf("\n--- Search Consumer ---\n");
    key.type = (KeyType)read_int("Search by 1. Consumer number  2. Name : ", 1, 2);
    if (key.type == BY_NUMBER) {
        int index;
        key.value.consumer_no = read_int("Enter consumer number: ", 1, MAX_CONSUMER);
        index = find_index(list, key.value.consumer_no);
        if (index < 0) printf("No consumer found with number %d.\n", key.value.consumer_no);
        else print_bill(&list->items[index]);
        return;
    }
    read_text("Enter name (or part of name): ", key.value.name, sizeof key.value.name);
    for (i = 0; i < list->count; ++i) {
        if (contains_ignore_case(list->items[i].name, key.value.name)) {
            printf("%-12d %-20.20s %-16.16s %10.2f\n", list->items[i].consumer_no,
                   list->items[i].name, list->items[i].address, list->items[i].units);
            ++found;
        }
    }
    if (found == 0) printf("No consumer name contains \"%s\".\n", key.value.name);
    else printf("%d matching consumer(s) found.\n", found);
}

static void update_consumer(ConsumerList *list) {
    int no, index;
    Consumer updated;
    printf("\n--- Update Consumer ---\n");
    no = read_int("Enter consumer number to update: ", 1, MAX_CONSUMER);
    index = find_index(list, no);
    if (index < 0) {
        printf("Consumer record not found.\n");
        return;
    }
    updated = list->items[index];
    printf("Enter revised details (consumer number stays unchanged).\n");
    read_text("Consumer name: ", updated.name, sizeof updated.name);
    read_text("Address: ", updated.address, sizeof updated.address);
    updated.units = read_units("Units consumed: ");
    list->items[index] = updated;
    if (save_records(list)) printf("Consumer record updated and saved.\n");
}

static void delete_consumer(ConsumerList *list) {
    int no, index;
    char answer[8];
    size_t i;
    printf("\n--- Delete Consumer ---\n");
    no = read_int("Enter consumer number to delete: ", 1, MAX_CONSUMER);
    index = find_index(list, no);
    if (index < 0) {
        printf("Consumer record not found.\n");
        return;
    }
    read_line("Confirm delete (y/n): ", answer, sizeof answer);
    if (answer[0] != 'y' && answer[0] != 'Y') {
        printf("Delete cancelled.\n");
        return;
    }
    for (i = (size_t)index; i + 1 < list->count; ++i) {
        list->items[i] = list->items[i + 1];
    }
    list->count--;
    if (save_records(list)) printf("Consumer deleted and records saved.\n");
}

static void calculate_individual_bill(const ConsumerList *list) {
    int no, index;
    printf("\n--- Calculate Bill ---\n");
    no = read_int("Enter consumer number: ", 1, MAX_CONSUMER);
    index = find_index(list, no);
    if (index < 0) printf("No consumer found with number %d.\n", no);
    else print_bill(&list->items[index]);
}

static void show_summary(const ConsumerList *list) {
    size_t i;
    double total_units = 0.0, total_amount = 0.0;
    for (i = 0; i < list->count; ++i) {
        total_units += list->items[i].units;
        total_amount += calculate_bill(list->items[i].units).total;
    }
    printf("\n----------- BILLING SUMMARY -----------\n");
    printf("Number of consumers : %zu\n", list->count);
    printf("Total units         : %.2f\n", total_units);
    printf("Total billed amount : %.2f\n", total_amount);
    if (list->count > 0)
        printf("Average bill        : %.2f\n", total_amount / (double)list->count);
    printf("---------------------------------------\n");
}

static void show_menu(void) {
    printf("\n====== ELECTRICITY BILL MANAGEMENT SYSTEM ======\n");
    printf("1. Add consumer\n");
    printf("2. Display all consumers\n");
    printf("3. Search consumer\n");
    printf("4. Update consumer\n");
    printf("5. Delete consumer\n");
    printf("6. Calculate bill\n");
    printf("7. Billing summary\n");
    printf("8. Save records\n");
    printf("0. Save and exit\n");
}

int main(void) {
    ConsumerList list;
    int choice;
    init_list(&list);
    load_records(&list);
    do {
        show_menu();
        choice = read_int("Enter your choice: ", 0, 8);
        switch (choice) {
            case 1: add_consumer(&list); break;
            case 2: display_all(&list); break;
            case 3: search_consumer(&list); break;
            case 4: update_consumer(&list); break;
            case 5: delete_consumer(&list); break;
            case 6: calculate_individual_bill(&list); break;
            case 7: show_summary(&list); break;
            case 8: if (save_records(&list)) printf("Records saved.\n"); break;
            case 0:
                if (save_records(&list)) printf("Records saved. Exiting program.\n");
                break;
            default: break;
        }
    } while (choice != 0);
    free(list.items);
    list.items = NULL;
    return 0;
}
