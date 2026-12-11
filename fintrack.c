#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TEXT 50
#define DATA_FILE "fintrack.dat"

typedef enum {
    INCOME = 1,
    EXPENSE = 2
} TransactionType;

typedef struct {
    int id;
    TransactionType type;
    char category[MAX_TEXT];
    char description[100];
    char date[11];
    double amount;
} Transaction;

typedef struct {
    double monthlyBudget;
    int transactionCount;
} FileHeader;

// Global variables
Transaction *transactions = NULL;
int count = 0;
int nextID = 1;
double monthlyBudget = 0.0;

// Function declarations
void loadData(void);
void saveData(void);
void addTransaction(TransactionType type);
void displayTransactions(void);
void setBudget(void);
void calculateBalance(void);
void calculateSavings(void);
void generateReport(void);
void searchTransaction(void);
void displayMenu(void);
void freeMemory(void);
int getInt(const char *message);
double getDouble(const char *message);
void getString(const char *message, char *buffer, int size);
int isValidDate(const char *date);
int isLeapYear(int year);
void checkBudget(const char *date);

// Integer input
int getInt(const char *message) {
    char buffer[100];
    int value;
    char extra;

    while (1) {
        printf("%s", message);

        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
            return 0;

        if (sscanf(buffer, " %d %c", &value, &extra) == 1)
            return value;

        printf("Invalid input! Enter an integer.\n");
    }
}

// Positive decimal input
double getDouble(const char *message) {
    char buffer[100];
    double value;
    char extra;

    while (1) {
        printf("%s", message);

        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
            return 0;

        if (sscanf(buffer, " %lf %c", &value, &extra) == 1
            && value > 0)
            return value;

        printf("Enter a valid amount greater than zero.\n");
    }
}

// String input
void getString(const char *message, char *buffer, int size) {
    printf("%s", message);

    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }

    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }

    buffer[strcspn(buffer, "\n")] = '\0';
}

// Leap year check
int isLeapYear(int year) {
    return (year % 400 == 0 ||
           (year % 4 == 0 && year % 100 != 0));
}

// Date validation
int isValidDate(const char *date) {
    int year, month, day;
    int daysInMonth[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (strlen(date) != 10 ||
        date[4] != '-' || date[7] != '-')
        return 0;

    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 &&
            (date[i] < '0' || date[i] > '9'))
            return 0;
    }

    if (sscanf(date, "%4d-%2d-%2d",
               &year, &month, &day) != 3)
        return 0;

    if (year < 2000 || year > 2100 ||
        month < 1 || month > 12)
        return 0;

    if (isLeapYear(year))
        daysInMonth[1] = 29;

    return day >= 1 && day <= daysInMonth[month - 1];
}

// Save records
void saveData(void) {
    FILE *fp = fopen(DATA_FILE, "wb");

    if (fp == NULL) {
        printf("Error saving data!\n");
        return;
    }

    FileHeader header = {monthlyBudget, count};

    fwrite(&header, sizeof(header), 1, fp);

    if (count > 0)
        fwrite(transactions, sizeof(Transaction), count, fp);

    fclose(fp);
}

// Load records
void loadData(void) {
    FILE *fp = fopen(DATA_FILE, "rb");

    if (fp == NULL)
        return;

    FileHeader header;

    if (fread(&header, sizeof(header), 1, fp) != 1 ||
        header.transactionCount < 0 ||
        header.transactionCount > 100000 ||
        header.monthlyBudget < 0) {
        fclose(fp);
        return;
    }

    monthlyBudget = header.monthlyBudget;
    count = header.transactionCount;

    if (count > 0) {
        transactions = malloc(count * sizeof(Transaction));

        if (transactions == NULL) {
            printf("Memory allocation failed!\n");
            count = 0;
            monthlyBudget = 0;
            fclose(fp);
            return;
        }

        if (fread(transactions, sizeof(Transaction),
                  count, fp) != (size_t)count) {
            free(transactions);
            transactions = NULL;
            count = 0;
            monthlyBudget = 0;
            fclose(fp);
            return;
        }

        for (int i = 0; i < count; i++) {
            if (transactions[i].id >= nextID)
                nextID = transactions[i].id + 1;
        }
    }

    fclose(fp);
}

// Check monthly budget for a transaction's month
void checkBudget(const char *date) {
    if (monthlyBudget <= 0)
        return;

    double total = 0;

    for (int i = 0; i < count; i++) {
        if (transactions[i].type == EXPENSE &&
            strncmp(transactions[i].date, date, 7) == 0) {
            total += transactions[i].amount;
        }
    }

    printf("Monthly expenses: Rs. %.2f\n", total);
    printf("Monthly budget: Rs. %.2f\n", monthlyBudget);

    if (total > monthlyBudget)
        printf("WARNING: Budget exceeded!\n");
    else
        printf("Remaining budget: Rs. %.2f\n",
               monthlyBudget - total);
}

// Add income or expense
void addTransaction(TransactionType type) {
    Transaction *temp = realloc(
        transactions,
        (count + 1) * sizeof(Transaction)
    );

    if (temp == NULL) {
        printf("Memory allocation failed!\n");
        return;
    }

    transactions = temp;

    Transaction *t = &transactions[count];

    t->id = nextID++;
    t->type = type;

    printf("\n--- ADD %s ---\n",
           type == INCOME ? "INCOME" : "EXPENSE");

    getString("Enter category: ",
              t->category, MAX_TEXT);

    getString("Enter description: ",
              t->description, sizeof(t->description));

    do {
        getString("Enter date (YYYY-MM-DD): ",
                  t->date, sizeof(t->date));

        if (!isValidDate(t->date))
            printf("Invalid date! Try again.\n");

    } while (!isValidDate(t->date));

    t->amount = getDouble("Enter amount (Rs.): ");

    count++;

    saveData();

    printf("\nTransaction added successfully!\n");
    printf("Transaction ID: %d\n", t->id);

    if (type == EXPENSE)
        checkBudget(t->date);
}

// Display all transactions
void displayTransactions(void) {
    if (count == 0) {
        printf("\nNo transactions available.\n");
        return;
    }

    printf("\n========== TRANSACTION HISTORY ==========\n");

    printf("%-5s %-10s %-15s %-12s %-12s\n",
           "ID", "TYPE", "CATEGORY", "DATE", "AMOUNT");

    for (int i = 0; i < count; i++) {
        printf("%-5d %-10s %-15s %-12s Rs. %.2f\n",
               transactions[i].id,
               transactions[i].type == INCOME
                   ? "INCOME" : "EXPENSE",
               transactions[i].category,
               transactions[i].date,
               transactions[i].amount);
    }
}

// Set monthly budget
void setBudget(void) {
    monthlyBudget = getDouble(
        "\nEnter monthly budget (Rs.): "
    );

    saveData();

    printf("Budget updated successfully!\n");
}

// Calculate balance
void calculateBalance(void) {
    double income = 0;
    double expense = 0;

    for (int i = 0; i < count; i++) {
        if (transactions[i].type == INCOME)
            income += transactions[i].amount;
        else
            expense += transactions[i].amount;
    }

    printf("\n========== ACCOUNT BALANCE ==========\n");
    printf("Total Income  : Rs. %.2f\n", income);
    printf("Total Expense : Rs. %.2f\n", expense);
    printf("Net Balance   : Rs. %.2f\n", income - expense);
}

// Calculate savings
void calculateSavings(void) {
    double income = 0;
    double expense = 0;

    for (int i = 0; i < count; i++) {
        if (transactions[i].type == INCOME)
            income += transactions[i].amount;
        else
            expense += transactions[i].amount;
    }

    double savings = income - expense;

    printf("\n========== SAVINGS SUMMARY ==========\n");
    printf("Total Income : Rs. %.2f\n", income);
    printf("Total Expense: Rs. %.2f\n", expense);
    printf("Total Savings: Rs. %.2f\n", savings);

    if (income > 0) {
        printf("Savings Rate : %.2f%%\n",
               (savings / income) * 100);
    } else {
        printf("Savings rate unavailable.\n");
    }
}

// Generate monthly report
void generateReport(void) {
    char month[8];
    double income = 0;
    double expense = 0;

    getString("Enter month (YYYY-MM): ",
              month, sizeof(month));

    if (strlen(month) != 7 ||
        month[4] != '-' ||
        month[0] < '0' || month[0] > '9' ||
        month[1] < '0' || month[1] > '9' ||
        month[2] < '0' || month[2] > '9' ||
        month[3] < '0' || month[3] > '9' ||
        month[5] < '0' || month[5] > '9' ||
        month[6] < '0' || month[6] > '9' ||
        atoi(month) < 2000 || atoi(month) > 2100 ||
        atoi(month + 5) < 1 || atoi(month + 5) > 12) {
        printf("Invalid month format!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (strncmp(transactions[i].date, month, 7) == 0) {
            if (transactions[i].type == INCOME)
                income += transactions[i].amount;
            else
                expense += transactions[i].amount;
        }
    }

    printf("\n========== MONTHLY REPORT ==========\n");
    printf("Month         : %s\n", month);
    printf("Total Income  : Rs. %.2f\n", income);
    printf("Total Expenses: Rs. %.2f\n", expense);
    printf("Net Savings   : Rs. %.2f\n", income - expense);

    if (monthlyBudget > 0) {
        printf("Budget        : Rs. %.2f\n", monthlyBudget);

        if (expense > monthlyBudget)
            printf("Status        : OVER BUDGET\n");
        else
            printf("Status        : WITHIN BUDGET\n");
    }
}

// Search transactions by category
void searchTransaction(void) {
    char category[MAX_TEXT];
    int found = 0;

    getString("\nEnter category to search: ",
              category, sizeof(category));

    printf("\n========== SEARCH RESULTS ==========\n");

    for (int i = 0; i < count; i++) {
        if (strcmp(transactions[i].category, category) == 0) {
            printf("ID: %d | %s | %s | Rs. %.2f\n",
                   transactions[i].id,
                   transactions[i].type == INCOME
                       ? "INCOME" : "EXPENSE",
                   transactions[i].date,
                   transactions[i].amount);

            found = 1;
        }
    }

    if (!found)
        printf("No matching transactions found.\n");
}

// Main menu
void displayMenu(void) {
    printf("\n========================================\n");
    printf("        FINTRACK - FINANCE MANAGER\n");
    printf("========================================\n");
    printf("1.  Add Income\n");
    printf("2.  Add Expense\n");
    printf("3.  View Transactions\n");
    printf("4.  Set Monthly Budget\n");
    printf("5.  Calculate Balance\n");
    printf("6.  Calculate Savings\n");
    printf("7.  Generate Monthly Report\n");
    printf("8.  Search Transactions\n");
    printf("9.  Exit\n");
    printf("========================================\n");
}

// Free allocated memory
void freeMemory(void) {
    free(transactions);
    transactions = NULL;
}

// Main function
int main(void) {
    int choice;

    loadData();

    printf("\nWelcome to FINTRACK!\n");
    printf("Your Personal Finance Manager\n");

    while (1) {
        displayMenu();

        choice = getInt("Enter your choice: ");

        switch (choice) {
            case 1:
                addTransaction(INCOME);
                break;

            case 2:
                addTransaction(EXPENSE);
                break;

            case 3:
                displayTransactions();
                break;

            case 4:
                setBudget();
                break;

            case 5:
                calculateBalance();
                break;

            case 6:
                calculateSavings();
                break;

            case 7:
                generateReport();
                break;

            case 8:
                searchTransaction();
                break;

            case 9:
                saveData();
                freeMemory();

                printf("\nThank you for using FINTRACK!\n");
                printf("Your data has been saved.\n");

                return 0;

            default:
                printf("Invalid choice! Please try again.\n");
        }
    }
}