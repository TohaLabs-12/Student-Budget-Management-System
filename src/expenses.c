#include "budget.h"
#include <math.h>

void addExpense(AppData *app)
{
    if (app->transactionCount >= MAX_TRANSACTIONS)
    {
        setStatus(app, "Transaction limit reached.");
        return;
    }

    double amount;
    const char *category = canonicalCategory(app->fields[2]);
    if (!isValidDescription(app->fields[0], sizeof(app->transactions[0].description)))
    {
        setStatus(app, "Enter a description (1-49 characters, no commas or quotes).");
        return;
    }
    if (!parseAmount(app->fields[1], &amount))
    {
        setStatus(app, "Enter a positive amount with up to 2 decimal places.");
        return;
    }
    if (!category)
    {
        setStatus(app, "Enter one of the listed expense categories.");
        return;
    }
    if (!isValidDate(app->fields[3]))
    {
        setStatus(app, "Enter a valid date in YYYY-MM-DD format.");
        return;
    }

    Transaction *t = &app->transactions[app->transactionCount];
    t->id = app->transactionCount == 0 ? 1 :
        app->transactions[app->transactionCount - 1].id + 1;
    strcpy(t->type, "Expense");
    strcpy(t->description, app->fields[0]);
    strcpy(t->category, category);
    t->amount = amount;
    strcpy(t->date, app->fields[3]);

    app->transactionCount++;
    calculateBalance(app);

    if (!saveTransactions(app))
    {
        app->transactionCount--;
        calculateBalance(app);
        return;
    }

    int year, month, day;
    sscanf(t->date, "%4d-%2d-%2d", &year, &month, &day);
    double limit = app->limits[year-2000][month-1];
    long long spent = 0;
    for (int i=0; i<app->transactionCount; i++)
    {
        Transaction *row = &app->transactions[i];
        if (!strcmp(row->type, "Expense") && !strncmp(row->date, t->date, 7))
            spent += llround(row->amount * 100);
    }
    int overBudget = limit > 0 && spent > llround(limit * 100);

    if (app->balance < 0 && overBudget)
        setStatus(app, "Expense saved. Warning: negative balance and monthly budget exceeded.");
    else if (app->balance < 0)
        setStatus(app, "Expense saved. Warning: your available balance is below zero.");
    else if (overBudget)
        setStatus(app, "Expense saved. Warning: monthly budget exceeded.");
    else
        setStatus(app, "Expense saved successfully.");

    for (int i = 0; i < 4; i++) app->fields[i][0] = '\0';
}
