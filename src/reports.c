#include "budget.h"
#include <math.h>

enum { MONTH, YEAR, ALL_TIME, CUSTOM };
static const char *categories[] = {
    "Food", "Transportation", "Accommodation", "Education",
    "Data and Internet", "Personal Care", "Entertainment", "Others"
};

typedef struct {
    long long income, expenses, category[8];
    int count;
} Summary;

/* Dates in YYYY-MM-DD order can be compared directly as strings. */
static int validPeriod(const AppData *app)
{
    const char (*d)[12] = app->reportDates;
    char date[24];
    switch (app->reportMode)
    {
        case MONTH:
            snprintf(date, sizeof(date), "%s-01", d[0]);
            return isValidDate(date);
        case YEAR:
            snprintf(date, sizeof(date), "%s-01-01", d[1]);
            return isValidDate(date);
        case CUSTOM:
            return isValidDate(d[2]) && isValidDate(d[3]) && strcmp(d[2],d[3]) <= 0;
        default: return 1;
    }
}

static void movePeriod(AppData *app, int direction)
{
    if (!validPeriod(app)) return;
    int mode = app->reportMode;
    if (mode != MONTH && mode != YEAR) return;
    char *date = app->reportDates[mode];
    int year = atoi(date);
    if (mode == YEAR)
    {
        year += direction;
        if (year >= 2000 && year <= 2100) snprintf(date,12,"%04d",year);
        return;
    }
    int month = atoi(date+5) + direction;
    if (month == 13) { month = 1; year++; }
    if (month == 0) { month = 12; year--; }
    if (year >= 2000 && year <= 2100 && month >= 1 && month <= 12)
        snprintf(date,12,"%04d-%02d",year,month);
}

static Summary summarize(const AppData *app)
{
    Summary result = {0};
    const char (*d)[12] = app->reportDates;
    for (int i=0; i<app->transactionCount; i++)
    {
        const Transaction *t = &app->transactions[i];
        if (app->reportMode == MONTH && strncmp(t->date,d[0],7)) continue;
        if (app->reportMode == YEAR && strncmp(t->date,d[1],4)) continue;
        if (app->reportMode == CUSTOM &&
            (strcmp(t->date,d[2]) < 0 || strcmp(t->date,d[3]) > 0)) continue;
        long long amount = llround(t->amount * 100);
        result.count++;
        if (!strcmp(t->type,"Income")) result.income += amount;
        else
        {
            result.expenses += amount;
            const char *name = canonicalCategory(t->category);
            int c = 0;
            while (c < 7 && (!name || strcmp(name,categories[c]))) c++;
            result.category[c] += amount;
        }
    }
    return result;
}

/* Clicking a field selects its existing value. Typing replaces it. */
static void dateField(AppData *app,int index,int x)
{
    Rectangle box = {x,149,180,38};
    Vector2 mouse = GetMousePosition();
    mouse.x -= 220;
    if (!reportsBlocked() && CheckCollisionPointRec(mouse,box) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        app->reportFocus = index + 4;
    int selected = app->reportFocus == index+4;
    int active = selected || app->reportFocus == index;
    char *value = app->reportDates[index];
    const int maxLength[] = {7,4,10,10};
    if (active && !reportsBlocked())
    {
        if (IsKeyPressed(KEY_BACKSPACE))
        {
            if (selected) value[0]=0;
            else if (*value) value[strlen(value)-1]=0;
            app->reportFocus = index;
            selected = 0;
        }
        int key;
        while ((key = GetCharPressed()) > 0)
        {
            if ((key < '0' || key > '9') && key != '-') continue;
            if (selected) value[0]=0;
            selected = 0;
            app->reportFocus = index;
            int n = (int)strlen(value);
            if (n < maxLength[index]) { value[n] = (char)key; value[n+1]=0; }
        }
    }
    DrawRectangleRec(box,selected ? (Color){213,238,224,255} : WHITE);
    DrawRectangleLinesEx(box,2,active ? DARKGREEN : LIGHTGRAY);
    DrawText(value,x+12,159,18,DARKGRAY);
}

void displayReports(AppData *app)
{
    drawPageTitle("Spending Reports");
    const char *tabs[] = {"Monthly","Yearly","All Time","Custom Range"};
    for (int i=0;i<4;i++)
    {
        int x = 40+i*202;
        if (drawButton(tabs[i],x,88,190,39))
        {
            app->reportMode=i;
            app->reportFocus=-1;
        }
        if (i == app->reportMode) DrawRectangle(x,131,190,3,DARKGREEN);
    }

    int mode = app->reportMode;
    if (mode == CUSTOM)
    {
        DrawText("From",40,159,17,DARKGRAY);
        dateField(app,2,98);
        DrawText("To",298,159,17,DARKGRAY);
        dateField(app,3,335);
        DrawText("YYYY-MM-DD   (inclusive)",540,160,16,GRAY);
    }
    else if (mode == ALL_TIME)
        DrawText("All recorded dates",40,157,20,DARKGREEN);
    else
    {
        if (drawButton("Previous",40,149,116,38))
        {
            movePeriod(app,-1);
            app->reportFocus=-1;
        }
        if (drawButton("Next",364,149,94,38))
        {
            movePeriod(app,1);
            app->reportFocus=-1;
        }
        dateField(app,mode,170);
        DrawText(mode==MONTH ? "Click and type YYYY-MM" : "Click and type YYYY",
                 480,159,17,GRAY);
    }
    if (!app->transactionsWritable)
    {
        DrawText("Check transactions.csv before viewing reports.",40,225,18,MAROON);
        return;
    }
    if (!validPeriod(app))
    {
        DrawText(mode == CUSTOM ? "Enter valid dates in order, starting with the earlier date."
                                : "Enter a valid period between 2000 and 2100.",40,225,17,MAROON);
        return;
    }

    Summary s = summarize(app);
    DrawLine(40,204,836,204,LIGHTGRAY);
    DrawText("Period summary",40,229,21,DARKGREEN);
    DrawText("Expenses by category",440,229,21,DARKGREEN);
    DrawText(TextFormat("%d transactions",s.count),40,268,17,GRAY);
    DrawText(TextFormat("Income    NGN %.2f",s.income/100.0),40,310,17,DARKGREEN);
    DrawText(TextFormat("Expenses  NGN %.2f",s.expenses/100.0),40,350,17,MAROON);
    DrawText(TextFormat("Net       NGN %.2f",(s.income-s.expenses)/100.0),40,390,17,DARKGRAY);
    if (mode == MONTH)
    {
        char *d = app->reportDates[0];
        double limit = app->limits[atoi(d)-2000][atoi(d+5)-1];
        DrawText(!app->budgetWritable ? "Check budget.csv" :
                 limit ? TextFormat("Budget    NGN %.2f",limit) : "No budget for this month",
                 40,434,16,DARKGRAY);
    }
    for (int c=0;c<8;c++)
    {
        int y=271+32*c;
        DrawText(categories[c],440,y,16,DARKGRAY);
        const char *value=TextFormat("%.2f",s.category[c]/100.0);
        DrawText(value,835-MeasureText(value,16),y,16,DARKGRAY);
    }
    DrawLine(40,533,836,533,LIGHTGRAY);
    DrawText("All amounts in NGN. Both reset buttons affect every month.",40,555,16,GRAY);
}
