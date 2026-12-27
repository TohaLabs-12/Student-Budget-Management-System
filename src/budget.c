#include "budget.h"

void setBudget(AppData *app)
{
    double limit;
    int month, year;

    if (!parseAmount(app->fields[0], &limit) ||
        !parseWholeNumber(app->fields[1], 1, 12, &month) ||
        !parseWholeNumber(app->fields[2], 2000, 2100, &year))
    {
        setStatus(app, "Enter a positive limit, month 1-12 and year 2000-2100.");
        return;
    }

    double previous = app->limits[year-2000][month-1];
    app->limits[year-2000][month-1] = limit;
    Budget oldBudget = app->budget;
    app->budget.monthlyLimit = limit;
    app->budget.month = month;
    app->budget.year = year;

    if (!saveBudget(app))
    {
        app->limits[year-2000][month-1] = previous;
        app->budget = oldBudget;
        calculateBalance(app);
        return;
    }

    calculateBalance(app);
    if (app->monthlyExpenses > app->budget.monthlyLimit)
        setStatus(app, "Monthly budget saved. Warning: spending already exceeds your limit.");
    else
        setStatus(app, "Monthly budget saved.");
}
