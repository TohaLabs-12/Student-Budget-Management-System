#ifndef BUDGET_H
#define BUDGET_H

#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_TRANSACTIONS 1000

typedef struct
{
    int id;
    char type[10];
    char description[50];
    char category[30];
    double amount;
    char date[15];
} Transaction;

typedef struct
{
    double monthlyLimit;
    int month;
    int year;
} Budget;

typedef enum
{
    SCREEN_DASHBOARD,
    SCREEN_INCOME,
    SCREEN_EXPENSE,
    SCREEN_TRANSACTIONS,
    SCREEN_BUDGET,
    SCREEN_REPORTS
} Screen;

typedef struct
{
    Transaction transactions[MAX_TRANSACTIONS];
    int transactionCount;
    Budget budget;
    double totalIncome;
    double totalExpenses;
    double balance;
    double monthlyIncome;
    double monthlyExpenses;

    /* Keep track of successful saves and protect unreadable files. */
    int transactionsWritable;
    int budgetWritable;
    int savedTransactionCount;
    Budget savedBudget;
    double limits[101][12]; /* Years 2000-2100, January through December */
    int reportMode, reportFocus;
    char reportDates[4][12]; /* month, year, start date, end date */

    Screen screen;
    int activeField;
    char fields[4][64];
    char status[120];
    float statusTimer;
} AppData;

void drawDashboard(AppData *app);
void addIncome(AppData *app);
void addExpense(AppData *app);
void viewTransactions(AppData *app);
void setBudget(AppData *app);
int reportsBlocked(void);
void displayReports(AppData *app);

int saveTransactions(AppData *app);
void loadTransactions(AppData *app);
int saveBudget(AppData *app);
void loadBudget(AppData *app);
int resetData(AppData *app, int resetAll);

void calculateBalance(AppData *app);
int isValidDate(const char *date);
int parseAmount(const char *text, double *amount);
int parseWholeNumber(const char *text, int min, int max, int *number);
int isValidDescription(const char *text, size_t capacity);
const char *canonicalCategory(const char *text);
void initializeApp(AppData *app);

void drawTextField(const char *label, char *value, int x, int y, int width, int fieldIndex, AppData *app);
int drawButton(const char *label, int x, int y, int width, int height);
void drawPageTitle(const char *title);
void setStatus(AppData *app, const char *message);
void setContentInputMode(int enabled);

#endif
