#include "budget.h"

void addIncome(AppData *app)
{
    if (app->transactionCount >= MAX_TRANSACTIONS)
    {
        setStatus(app, "Transaction limit reached.");
        return;
    }

    double amount;
    if (!isValidDescription(app->fields[0], sizeof(app->transactions[0].description)))
    {
        setStatus(app, "Enter a source (1-49 characters, no commas or quotes).");
        return;
    }
    if (!parseAmount(app->fields[1], &amount))
    {
        setStatus(app, "Enter a positive amount with up to 2 decimal places.");
        return;
    }
    if (!isValidDate(app->fields[2]))
    {
        setStatus(app, "Enter a valid date in YYYY-MM-DD format.");
        return;
    }

    Transaction *t = &app->transactions[app->transactionCount];
    t->id = app->transactionCount == 0 ? 1 :
        app->transactions[app->transactionCount - 1].id + 1;
    strcpy(t->type, "Income");
    strcpy(t->description, app->fields[0]);
    strcpy(t->category, "Income");
    t->amount = amount;
    strcpy(t->date, app->fields[2]);

    app->transactionCount++;
    calculateBalance(app);

    /* Roll back the in-memory record if the file could not be saved. */
    if (!saveTransactions(app))
    {
        app->transactionCount--;
        calculateBalance(app);
        return;
    }

    for (int i = 0; i < 4; i++) app->fields[i][0] = '\0';
    setStatus(app, "Income saved successfully.");
}
