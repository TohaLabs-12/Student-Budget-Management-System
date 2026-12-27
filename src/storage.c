/* Exclude Windows drawing APIs that use the same names as raylib. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

#include "budget.h"
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#define TRANSACTIONS_FILE "data/transactions.csv"
#define BUDGET_FILE "data/budget.csv"
#define TRANSACTIONS_TEMP "data/transactions.csv.tmp"
#define BUDGET_TEMP "data/budget.csv.tmp"
#define CSV_HEADER "id,type,description,category,amount,date"

/* Replace the old file only after the new file has been written and closed. */
static int replaceFile(const char *temporary, const char *destination)
{
#ifdef _WIN32
    return MoveFileExA(temporary, destination,
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporary, destination) == 0;
#endif
}

/* Read one complete line; reject overlong lines and embedded NUL bytes.
   Return 1 for a line, 0 for end of file, -1 for an error. */
static int readLine(FILE *file, char *line, size_t capacity)
{
    size_t length = 0;
    int ch;
    while ((ch = fgetc(file)) != EOF && ch != '\n')
    {
        if (ch == 0 || length + 1 >= capacity) return -1;
        line[length++] = (char)ch;
    }
    if (ferror(file)) return -1;
    if (ch == EOF && length == 0) return 0;
    if (length && line[length - 1] == '\r') length--;
    line[length] = '\0';
    return 1;
}

/* Split a simple CSV line into exactly count fields. */
static int splitFields(char *line, char **fields, int count)
{
    fields[0] = line;
    int n = 1;
    for (char *p = line; *p; p++)
    {
        if (*p == ',')
        {
            if (n == count) return 0;
            *p = '\0';
            fields[n++] = p + 1;
        }
    }
    return n == count;
}

static int finishSave(FILE *file, int ok, const char *temporary,
                      const char *destination)
{
    if (fclose(file) != 0) ok = 0;
    if (ok && replaceFile(temporary, destination)) return 1;
    remove(temporary);
    return 0;
}

int saveTransactions(AppData *app)
{
    if (!app->transactionsWritable)
    {
        setStatus(app, "Transaction CSV needs repair. Nothing was saved.");
        return 0;
    }

    /* Avoid rewriting unchanged records on exit. */
    if (app->transactionCount == app->savedTransactionCount) return 1;

    FILE *file = fopen(TRANSACTIONS_TEMP, "w");
    if (!file)
    {
        setStatus(app, "Could not save transactions. Check the data folder.");
        return 0;
    }

    int ok = fprintf(file, "%s\n", CSV_HEADER) >= 0;
    for (int i = 0; ok && i < app->transactionCount; i++)
    {
        Transaction *t = &app->transactions[i];
        ok = fprintf(file, "%d,%s,%s,%s,%.2f,%s\n",
                     t->id, t->type, t->description, t->category,
                     t->amount, t->date) >= 0;
    }

    if (!finishSave(file, ok, TRANSACTIONS_TEMP, TRANSACTIONS_FILE))
    {
        setStatus(app, "Transaction save failed. Your previous file was kept.");
        return 0;
    }

    app->savedTransactionCount = app->transactionCount;
    return 1;
}

void loadTransactions(AppData *app)
{
    app->transactionsWritable = 0;
    app->transactionCount = 0;
    FILE *file = fopen(TRANSACTIONS_FILE, "r");
    if (!file)
    {
        /* Missing files are valid for a new installation. */
        app->transactionsWritable = errno == ENOENT;
        return;
    }

    char line[256];
    int result = readLine(file, line, sizeof(line));
    int ok = result == 0 || (result == 1 && strcmp(line, CSV_HEADER) == 0);

    while (ok && (result = readLine(file, line, sizeof(line))) == 1)
    {
        if (line[0] == '\0') continue;
        if (app->transactionCount >= MAX_TRANSACTIONS)
        {
            ok = 0;
            break;
        }

        char *fields[6];
        Transaction t = {0};
        if (!splitFields(line, fields, 6) ||
            !parseWholeNumber(fields[0], 1, MAX_TRANSACTIONS, &t.id) ||
            t.id != app->transactionCount + 1 ||
            (strcmp(fields[1], "Income") != 0 && strcmp(fields[1], "Expense") != 0) ||
            !isValidDescription(fields[2], sizeof(t.description)) ||
            !isValidDescription(fields[3], sizeof(t.category)) ||
            !parseAmount(fields[4], &t.amount) || !isValidDate(fields[5]))
        {
            ok = 0;
            break;
        }

        strcpy(t.type, fields[1]);
        strcpy(t.description, fields[2]);
        strcpy(t.category, fields[3]);
        strcpy(t.date, fields[5]);
        app->transactions[app->transactionCount++] = t;
    }

    if (result < 0) ok = 0;
    if (fclose(file) != 0) ok = 0;
    if (!ok)
    {
        /* Never silently discard bad rows and overwrite the original CSV. */
        app->transactionCount = 0;
        return;
    }
    app->savedTransactionCount = app->transactionCount;
    app->transactionsWritable = 1;
}

int saveBudget(AppData *app)
{
    if (!app->budgetWritable)
    {
        setStatus(app, "Budget CSV needs repair. Nothing was saved.");
        return 0;
    }
    if (app->budget.monthlyLimit == app->savedBudget.monthlyLimit &&
        app->budget.month == app->savedBudget.month &&
        app->budget.year == app->savedBudget.year)
        return 1;

    FILE *file = fopen(BUDGET_TEMP, "w");
    if (!file)
    {
        setStatus(app, "Could not save budget. Check the data folder.");
        return 0;
    }

    int ok = fprintf(file, "%.2f,%d,%d\n", app->budget.monthlyLimit,
                     app->budget.month, app->budget.year) >= 0;
    /* First row is the dashboard budget. Write other months once each. */
    for (int y = 0; ok && y < 101; y++)
        for (int m = 0; ok && m < 12; m++)
        {
            double limit = app->limits[y][m];
            if (limit <= 0 || (y+2000 == app->budget.year && m+1 == app->budget.month))
                continue;
            ok = fprintf(file, "%.2f,%d,%d\n", limit, m+1, y+2000) >= 0;
        }
    if (!finishSave(file, ok, BUDGET_TEMP, BUDGET_FILE))
    {
        setStatus(app, "Budget save failed. Your previous file was kept.");
        return 0;
    }

    app->savedBudget = app->budget;
    return 1;
}

void loadBudget(AppData *app)
{
    app->budgetWritable = 0;
    app->budget = (Budget){0};
    FILE *file = fopen(BUDGET_FILE, "r");
    if (!file)
    {
        app->budgetWritable = errno == ENOENT;
        return;
    }

    char line[128];
    Budget first = {0};
    int result = 0, ok = 1, rows = 0, empty = 0;
    memset(app->limits, 0, sizeof(app->limits));
    while ((result = readLine(file, line, sizeof(line))) == 1)
    {
        if (!line[0]) continue;
        if (rows == 0 && (!strcmp(line, "0.00,0,0") || !strcmp(line, "0,0,0")))
        {
            empty = 1;
            rows++;
            continue;
        }
        char *fields[3];
        Budget row = {0};
        if (empty || !splitFields(line, fields, 3) ||
            !parseAmount(fields[0], &row.monthlyLimit) ||
            !parseWholeNumber(fields[1], 1, 12, &row.month) ||
            !parseWholeNumber(fields[2], 2000, 2100, &row.year) ||
            app->limits[row.year-2000][row.month-1] != 0)
        {
            ok = 0;
            break;
        }
        app->limits[row.year-2000][row.month-1] = row.monthlyLimit;
        if (rows++ == 0) first = row;
    }
    if (fclose(file) != 0 || result < 0 || !ok)
    {
        memset(app->limits, 0, sizeof(app->limits));
        return;
    }
    app->budget = app->savedBudget = first;
    app->budgetWritable = 1;
}

/* Data management: backup the original CSV files before clearing either one. */
static int createDirectory(const char *path)
{
#ifdef _WIN32
    return _mkdir(path);
#else
    return mkdir(path, 0700);
#endif
}

static void removeDirectory(const char *path)
{
#ifdef _WIN32
    _rmdir(path);
#else
    rmdir(path);
#endif
}

/* Copy the exact original bytes. If a never-created file is missing,
   write the equivalent empty CSV into the backup instead. */
static int backupFile(const char *source, const char *destination,
                      const char *emptyContents, int allowMissing)
{
    FILE *input = fopen(source, "rb");
    if (!input && (errno != ENOENT || !allowMissing)) return 0;

    FILE *output = fopen(destination, "wb");
    if (!output)
    {
        if (input) fclose(input);
        return 0;
    }

    int ok = 1;
    if (input)
    {
        unsigned char buffer[1024];
        size_t bytes;
        while ((bytes = fread(buffer, 1, sizeof(buffer), input)) > 0)
        {
            if (fwrite(buffer, 1, bytes, output) != bytes)
            {
                ok = 0;
                break;
            }
        }
        if (ferror(input)) ok = 0;
        if (fclose(input) != 0) ok = 0;
    }
    else
    {
        ok = fputs(emptyContents, output) >= 0;
    }

    if (fclose(output) != 0) ok = 0;
    if (!ok) remove(destination);
    return ok;
}

static int createDataBackup(AppData *app, char *folder, size_t capacity)
{
    char stamp[24];
    time_t now = time(NULL);
    struct tm *date = localtime(&now);
    if (!date || !strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", date))
        return 0;

    /* A numbered suffix prevents two resets from overwriting a backup. */
    int created = 0;
    for (int i = 1; i <= 999; i++)
    {
        int n = snprintf(folder, capacity, "data/backup-%s-%03d", stamp, i);
        if (n < 0 || (size_t)n >= capacity) return 0;
        if (createDirectory(folder) == 0)
        {
            created = 1;
            break;
        }
        if (errno != EEXIST) return 0;
    }
    if (!created) return 0;

    char transactions[128], budget[128];
    snprintf(transactions, sizeof(transactions), "%s/transactions.csv", folder);
    snprintf(budget, sizeof(budget), "%s/budget.csv", folder);

    /* Protect both files, including the one retained by Clear Transactions. */
    if (!backupFile(TRANSACTIONS_FILE, transactions, CSV_HEADER "\n",
                    app->savedTransactionCount == 0) ||
        !backupFile(BUDGET_FILE, budget, "0.00,0,0\n",
                    app->savedBudget.monthlyLimit == 0 &&
                    app->savedBudget.month == 0 && app->savedBudget.year == 0))
    {
        remove(transactions);
        remove(budget);
        removeDirectory(folder);
        return 0;
    }
    return 1;
}

int resetData(AppData *app, int resetAll)
{
    /* Do not reset data if startup found an unreadable or malformed file. */
    if (!app->transactionsWritable || !app->budgetWritable)
    {
        setStatus(app, "Repair the CSV files before clearing data.");
        return 0;
    }

    double oldLimits[101][12];
    memcpy(oldLimits, app->limits, sizeof(oldLimits));
    int oldCount = app->transactionCount;
    Budget oldBudget = app->budget;
    int hadBudget = oldBudget.monthlyLimit != 0 ||
        oldBudget.month != 0 || oldBudget.year != 0;

    if (oldCount == 0 && (!resetAll || !hadBudget))
    {
        setStatus(app, "There is no data to clear.");
        return 1;
    }

    char backup[64], message[120];
    if (!createDataBackup(app, backup, sizeof(backup)))
    {
        setStatus(app, "Backup failed. No data was cleared.");
        return 0;
    }

    /* Reset the smaller budget file first. If it fails, transactions
       are untouched. If the transaction save fails, restore the budget. */
    if (resetAll && hadBudget)
    {
        memset(app->limits, 0, sizeof(app->limits));
        app->budget = (Budget){0};
        if (!saveBudget(app))
        {
            memcpy(app->limits, oldLimits, sizeof(oldLimits));
            app->budget = oldBudget;
            calculateBalance(app);
            setStatus(app, "Reset failed. No data cleared; backup saved.");
            return 0;
        }
    }

    app->transactionCount = 0;
    if (!saveTransactions(app))
    {
        app->transactionCount = oldCount;

        if (resetAll && hadBudget)
        {
            memcpy(app->limits, oldLimits, sizeof(oldLimits));
            app->budget = oldBudget;
            if (!saveBudget(app))
            {
                /* The prior reset of the budget was committed, but restoring
                   it failed. Keep memory consistent and protect the backup. */
                memset(app->limits, 0, sizeof(app->limits));
                app->budget = app->savedBudget;
                app->budgetWritable = 0;
                calculateBalance(app);
                snprintf(message, sizeof(message),
                         "Reset incomplete. Restore backup: %s", backup);
                setStatus(app, message);
                app->statusTimer = 15.0f;
                return 0;
            }
        }
        calculateBalance(app);
        setStatus(app, "Clear failed. Original data retained; backup saved.");
        return 0;
    }

    memset(app->transactions, 0, sizeof(app->transactions));
    calculateBalance(app);

    snprintf(message, sizeof(message), "%s. Backup: %s",
             resetAll ? "All data reset" : "Transactions cleared", backup);
    setStatus(app, message);
    app->statusTimer = 10.0f;
    return 1;
}
