#include "budget.h"
#include <ctype.h>
#include <math.h>

/* Only valid calendar dates in exactly YYYY-MM-DD format. */
int isValidDate(const char *date)
{
    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-')
        return 0;

    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char)date[i]))
            return 0;

    int year, month, day;
    if (sscanf(date, "%4d-%2d-%2d", &year, &month, &day) != 3)
        return 0;
    if (year < 2000 || year > 2100 || month < 1 || month > 12 || day < 1)
        return 0;

    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int leap = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
    if (leap) daysInMonth[1] = 29;
    return day <= daysInMonth[month - 1];
}

/* Accept ordinary positive money values with up to two decimal places.
   The per-record limit keeps totals within a safe integer-kobo range. */
int parseAmount(const char *text, double *amount)
{
    long long naira = 0;
    int kobo = 0, digits = 0;

    while (isspace((unsigned char)*text)) text++;
    if (!isdigit((unsigned char)*text)) return 0;

    while (isdigit((unsigned char)*text))
    {
        naira = naira * 10 + (*text++ - '0');
        if (naira > 1000000000LL) return 0;
    }

    if (*text == '.')
    {
        text++;
        while (isdigit((unsigned char)*text))
        {
            if (digits == 2) return 0;
            kobo = kobo * 10 + (*text++ - '0');
            digits++;
        }
        if (digits == 0) return 0;
        if (digits == 1) kobo *= 10;
    }

    while (isspace((unsigned char)*text)) text++;
    if (*text != '\0') return 0;

    long long totalKobo = naira * 100 + kobo;
    if (totalKobo <= 0 || totalKobo > 100000000000LL) return 0;

    *amount = totalKobo / 100.0;
    return 1;
}

int parseWholeNumber(const char *text, int min, int max, int *number)
{
    int value = 0;
    while (isspace((unsigned char)*text)) text++;
    if (!isdigit((unsigned char)*text)) return 0;
    while (isdigit((unsigned char)*text))
    {
        int digit = *text++ - '0';
        if (value > max / 10 || (value == max / 10 && digit > max % 10))
            return 0;
        value = value * 10 + digit;
    }
    while (isspace((unsigned char)*text)) text++;
    if (*text != '\0' || value < min || value > max) return 0;
    *number = value;
    return 1;
}

/* The existing CSV format uses unquoted, comma-separated fields. */
int isValidDescription(const char *text, size_t capacity)
{
    int hasText = 0;
    if (strlen(text) >= capacity) return 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++)
    {
        if (*p == ',' || *p == '"' || iscntrl(*p)) return 0;
        if (!isspace(*p)) hasText = 1;
    }
    return hasText;
}

static int equalCategory(const char *text, const char *category)
{
    while (isspace((unsigned char)*text)) text++;
    while (*category && tolower((unsigned char)*text) ==
                        tolower((unsigned char)*category))
    {
        text++;
        category++;
    }
    if (*category) return 0;
    while (isspace((unsigned char)*text)) text++;
    return *text == '\0';
}

/* Return the standard spelling used by the reports. */
const char *canonicalCategory(const char *text)
{
    const char *categories[] = {
        "Food", "Transportation", "Accommodation", "Education",
        "Data and Internet", "Personal Care", "Entertainment", "Others"
    };
    for (int i = 0; i < 8; i++)
        if (equalCategory(text, categories[i])) return categories[i];
    if (equalCategory(text, "Transport")) return "Transportation";
    if (equalCategory(text, "Data") || equalCategory(text, "Internet"))
        return "Data and Internet";
    if (equalCategory(text, "Other")) return "Others";
    return NULL;
}

void calculateBalance(AppData *app)
{
    long long income = 0, expenses = 0, monthlyIncome = 0, monthlyExpenses = 0;
    for (int i = 0; i < app->transactionCount; i++)
    {
        Transaction *t = &app->transactions[i];
        int year = 0, month = 0, day = 0;
        sscanf(t->date, "%4d-%2d-%2d", &year, &month, &day);

        /* Add whole kobo to avoid accumulated floating-point errors. */
        long long kobo = llround(t->amount * 100.0);
        int inMonth = month == app->budget.month && year == app->budget.year;

        if (strcmp(t->type, "Income") == 0)
        {
            income += kobo;
            if (inMonth) monthlyIncome += kobo;
        }
        else if (strcmp(t->type, "Expense") == 0)
        {
            expenses += kobo;
            if (inMonth) monthlyExpenses += kobo;
        }
    }
    app->totalIncome = income / 100.0;
    app->totalExpenses = expenses / 100.0;
    app->monthlyIncome = monthlyIncome / 100.0;
    app->monthlyExpenses = monthlyExpenses / 100.0;
    app->balance = (income - expenses) / 100.0;
}

void initializeApp(AppData *app)
{
    memset(app, 0, sizeof(*app));
    app->screen = SCREEN_DASHBOARD;
    app->activeField = 0;
    time_t now = time(NULL);
    struct tm *today = localtime(&now);
    char date[16] = "2000-01-01";
    if (today) strftime(date, sizeof(date), "%Y-%m-%d", today);
    if (!isValidDate(date)) strcpy(date, "2000-01-01");
    memcpy(app->reportDates[0], date, 7);
    memcpy(app->reportDates[1], date, 4);
    memcpy(app->reportDates[2], date, 8);
    strcat(app->reportDates[2], "01");
    strcpy(app->reportDates[3], date);
    app->reportFocus = -1;
    loadTransactions(app);
    loadBudget(app);
    calculateBalance(app);

    if (!app->transactionsWritable && !app->budgetWritable)
        setStatus(app, "Both CSV files need checking. Saving is disabled.");
    else if (!app->transactionsWritable)
        setStatus(app, "Transaction file needs checking. Transaction saving is disabled.");
    else if (!app->budgetWritable)
        setStatus(app, "Budget file needs checking. Budget saving is disabled.");

    if (!app->transactionsWritable || !app->budgetWritable)
        app->statusTimer = 15.0f;
}
