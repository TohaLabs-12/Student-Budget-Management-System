#include "budget.h"

void drawDashboard(AppData *app)
{
    drawPageTitle("Dashboard");
    DrawText("Your financial overview", 40, 92, 18, GRAY);

    DrawRectangleRounded((Rectangle){40, 145, 245, 125}, 0.12f, 8, (Color){225, 242, 231, 255});
    DrawText("TOTAL INCOME", 60, 165, 16, DARKGREEN);
    DrawText(TextFormat("NGN %.2f", app->totalIncome), 60, 205, 24, DARKGREEN);

    DrawRectangleRounded((Rectangle){310, 145, 245, 125}, 0.12f, 8, (Color){250, 232, 226, 255});
    DrawText("TOTAL EXPENSES", 330, 165, 16, MAROON);
    DrawText(TextFormat("NGN %.2f", app->totalExpenses), 330, 205, 24, MAROON);

    DrawRectangleRounded((Rectangle){580, 145, 245, 125}, 0.12f, 8, (Color){230, 237, 250, 255});
    DrawText("AVAILABLE BALANCE", 600, 165, 16, DARKBLUE);
    DrawText(TextFormat("NGN %.2f", app->balance), 600, 205, 24, DARKBLUE);

    DrawText(app->budget.month ? TextFormat("Monthly budget   %02d/%d", app->budget.month, app->budget.year) : "No monthly budget set", 40, 315, 22, DARKGRAY);
    DrawText(TextFormat("Limit: NGN %.2f", app->budget.monthlyLimit), 40, 350, 18, GRAY);
    float progress = 0.0f;
    if (app->budget.monthlyLimit > 0)
        progress = app->monthlyExpenses / app->budget.monthlyLimit;
    if (progress > 1.0f) progress = 1.0f;
    DrawRectangle(40, 390, 700, 22, LIGHTGRAY);
    DrawRectangle(40, 390, (int)(700 * progress), 22, progress >= 1.0f ? RED : GREEN);
    DrawText(TextFormat("Spent this budget month: NGN %.2f", app->monthlyExpenses), 40, 425, 17, GRAY);

    if (app->budget.monthlyLimit > 0 && app->monthlyExpenses > app->budget.monthlyLimit)
        DrawText("Warning: spending is above your monthly budget.", 40, 470, 18, RED);
    else
        DrawText("Keep recording your income and expenses to monitor your money.", 40, 470, 17, DARKGREEN);

    DrawText(TextFormat("Transactions recorded: %d", app->transactionCount), 40, 525, 18, DARKGRAY);
}
