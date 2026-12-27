#include "budget.h"

void viewTransactions(AppData *app)
{
    drawPageTitle("Transaction History");
    DrawText("ID", 42, 100, 16, DARKGREEN);
    DrawText("TYPE", 90, 100, 16, DARKGREEN);
    DrawText("DESCRIPTION", 190, 100, 16, DARKGREEN);
    DrawText("CATEGORY", 420, 100, 16, DARKGREEN);
    DrawText("AMOUNT (NGN)", 590, 100, 16, DARKGREEN);
    DrawText("DATE", 770, 100, 16, DARKGREEN);
    DrawLine(40, 128, 850, 128, LIGHTGRAY);

    int start = app->transactionCount > 14 ? app->transactionCount - 14 : 0;
    int y = 142;
    for (int i = app->transactionCount - 1; i >= start; i--)
    {
        Transaction *t = &app->transactions[i];
        DrawText(TextFormat("%d", t->id), 42, y, 15, DARKGRAY);
        DrawText(t->type, 90, y, 15, strcmp(t->type, "Income") == 0 ? DARKGREEN : MAROON);
        DrawText(t->description, 190, y, 15, DARKGRAY);
        DrawText(t->category, 420, y, 15, DARKGRAY);
        DrawText(TextFormat("%.2f", t->amount), 590, y, 15, DARKGRAY);
        DrawText(t->date, 770, y, 15, DARKGRAY);
        y += 30;
    }

    if (app->transactionCount == 0)
        DrawText("No transactions yet. Add income or an expense to get started.", 42, 160, 18, GRAY);
    DrawText(TextFormat("Total records: %d (showing latest 14)", app->transactionCount), 42, 590, 15, GRAY);
}
