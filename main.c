#include "budget.h"

static int contentInputMode = 0;
static int inputBlocked = 0;
int reportsBlocked(void) { return inputBlocked; }

typedef enum
{
    RESET_NONE,
    CLEAR_TRANSACTIONS,
    RESET_ALL_DATA
} ResetAction;

static ResetAction pendingReset = RESET_NONE;

void setContentInputMode(int enabled) { contentInputMode = enabled; }

static void clearFields(AppData *app)
{
    for (int i = 0; i < 4; i++) app->fields[i][0] = '\0';
    app->activeField = 0;
}

static void handleTextInput(AppData *app)
{
    int key = GetCharPressed();
    while (key > 0)
    {
        if (app->activeField >= 0 && app->activeField < 4)
        {
            int len = (int)strlen(app->fields[app->activeField]);
            if (key >= 32 && key <= 125 && len < 62)
            {
                app->fields[app->activeField][len] = (char)key;
                app->fields[app->activeField][len + 1] = '\0';
            }
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && app->activeField >= 0 && app->activeField < 4)
    {
        int len = (int)strlen(app->fields[app->activeField]);
        if (len > 0) app->fields[app->activeField][len - 1] = '\0';
    }
}

void drawTextField(const char *label, char *value, int x, int y, int width, int fieldIndex, AppData *app)
{
    DrawText(label, x, y, 18, DARKGRAY);
    Rectangle box = { (float)x, (float)y + 25, (float)width, 42 };
    Color border = (app->activeField == fieldIndex) ? DARKGREEN : LIGHTGRAY;
    DrawRectangleRec(box, RAYWHITE);
    DrawRectangleLinesEx(box, 2, border);
    DrawText(value, x + 10, y + 36, 18, BLACK);
    Vector2 mouse = GetMousePosition();
    mouse.x -= 220.0f;
    if (!inputBlocked && CheckCollisionPointRec(mouse, box) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        app->activeField = fieldIndex;
}

static int drawColoredButton(const char *label, int x, int y, int width,
                             int height, Color normal, Color highlighted)
{
    Rectangle button = { (float)x, (float)y, (float)width, (float)height };
    Vector2 mouse = GetMousePosition();
    if (contentInputMode) mouse.x -= 220.0f;
    int hover = !inputBlocked && CheckCollisionPointRec(mouse, button);
    DrawRectangleRounded(button, 0.18f, 8, hover ? highlighted : normal);
    int fontSize = 18;
    int textWidth = MeasureText(label, fontSize);
    DrawText(label, x + (width - textWidth) / 2, y + (height - fontSize) / 2, fontSize, WHITE);
    return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

int drawButton(const char *label, int x, int y, int width, int height)
{
    return drawColoredButton(label, x, y, width, height, DARKGREEN, GREEN);
}

static int drawDangerButton(const char *label, int x, int y, int width, int height)
{
    return drawColoredButton(label, x, y, width, height, MAROON, RED);
}

void drawPageTitle(const char *title)
{
    DrawText(title, 40, 28, 30, DARKGREEN);
    DrawLine(40, 72, 860, 72, LIGHTGRAY);
}

void setStatus(AppData *app, const char *message)
{
    snprintf(app->status, sizeof(app->status), "%s", message);
    app->statusTimer = 4.0f;
}

static void drawSidebar(AppData *app)
{
    DrawRectangle(0, 0, 220, 600, (Color){ 24, 74, 55, 255 });
    DrawText("STUDENT", 28, 28, 22, WHITE);
    DrawText("BUDGET MANAGER", 28, 54, 17, (Color){ 190, 225, 205, 255 });

    if (drawButton("Dashboard", 20, 115, 180, 42)) app->screen = SCREEN_DASHBOARD;
    if (drawButton("Add Income", 20, 168, 180, 42)) { app->screen = SCREEN_INCOME; clearFields(app); }
    if (drawButton("Add Expense", 20, 221, 180, 42)) { app->screen = SCREEN_EXPENSE; clearFields(app); }
    if (drawButton("Transactions", 20, 274, 180, 42)) app->screen = SCREEN_TRANSACTIONS;
    if (drawButton("Monthly Budget", 20, 327, 180, 42)) { app->screen = SCREEN_BUDGET; clearFields(app); }
    if (drawButton("Reports", 20, 380, 180, 42)) app->screen = SCREEN_REPORTS;

    DrawText("Local student account", 24, 550, 13, (Color){ 190, 225, 205, 255 });
}

static void drawIncomeForm(AppData *app)
{
    drawPageTitle("Add Income");
    DrawText("Enter the details of money received.", 40, 92, 18, GRAY);
    drawTextField("Income source", app->fields[0], 40, 145, 430, 0, app);
    drawTextField("Amount (e.g. 15000)", app->fields[1], 40, 235, 430, 1, app);
    drawTextField("Date (YYYY-MM-DD)", app->fields[2], 40, 325, 430, 2, app);
    DrawText("Click a field and type. Use Backspace to edit.", 40, 405, 15, GRAY);
    if (drawButton("Save Income", 40, 455, 180, 46)) addIncome(app);
    if (drawButton("Clear", 235, 455, 120, 46)) clearFields(app);
}

static void drawExpenseForm(AppData *app)
{
    drawPageTitle("Add Expense");
    DrawText("Record money spent. Expenses can exceed your balance, but a warning will appear.", 40, 92, 16, GRAY);
    drawTextField("Description", app->fields[0], 40, 135, 430, 0, app);
    drawTextField("Amount (e.g. 2500)", app->fields[1], 40, 225, 430, 1, app);
    drawTextField("Category", app->fields[2], 40, 315, 430, 2, app);
    drawTextField("Date (YYYY-MM-DD)", app->fields[3], 40, 405, 430, 3, app);
    DrawText("Categories: Food, Transportation, Accommodation, Education, Data and Internet, Personal Care, Entertainment, Others", 40, 495, 13, GRAY);
    if (drawButton("Save Expense", 40, 535, 180, 44)) addExpense(app);
}

static void drawBudgetForm(AppData *app)
{
    drawPageTitle("Monthly Budget");
    DrawText("Set the spending limit for a month.", 40, 100, 18, GRAY);
    drawTextField("Monthly limit (e.g. 50000)", app->fields[0], 40, 160, 430, 0, app);
    drawTextField("Month (1-12)", app->fields[1], 40, 250, 200, 1, app);
    drawTextField("Year (e.g. 2026)", app->fields[2], 270, 250, 200, 2, app);
    int m, y;
    if (parseWholeNumber(app->fields[1],1,12,&m) &&
        parseWholeNumber(app->fields[2],2000,2100,&y))
        DrawText(TextFormat("Saved for %02d/%d: NGN %.2f", m,y,app->limits[y-2000][m-1]),40,355,18,DARKGREEN);
    else
        DrawText("Enter a month and year to check its saved limit.",40,355,17,DARKGRAY);
    DrawText("Saving updates only that month and selects it on the dashboard.",40,480,16,GRAY);
    if (drawButton("Save Budget", 40, 410, 180, 46)) setBudget(app);
}

/* Keep data-management controls on the existing Reports screen. */
static void drawReportsPage(AppData *app)
{
    displayReports(app);

    if (drawDangerButton("Clear Transactions", 403, 21, 226, 42))
        pendingReset = CLEAR_TRANSACTIONS;
    if (drawDangerButton("Reset All Data", 645, 21, 185, 42))
        pendingReset = RESET_ALL_DATA;
}

/* This dialog is drawn in window coordinates, outside the content camera. */
static void drawResetDialog(AppData *app, int wasOpen)
{
    int resetAll = pendingReset == RESET_ALL_DATA;

    DrawRectangle(0, 0, 1100, 650, (Color){0, 0, 0, 120});
    DrawRectangleRounded((Rectangle){280, 190, 540, 270}, 0.08f, 8, RAYWHITE);
    DrawText(resetAll ? "Reset all data?" : "Clear all transactions?",
             310, 218, 26, MAROON);
    DrawLine(310, 256, 790, 256, LIGHTGRAY);
    DrawText("All months of income and expenses will be cleared.", 310, 277, 16, DARKGRAY);
    DrawText(resetAll ? "All monthly budgets will also be removed."
                      : "All monthly budgets will be kept.", 310, 306, 17, DARKGRAY);
    DrawText("A backup will be saved before any data is cleared.", 310, 342, 16, DARKGREEN);

    /* Only the confirmation controls are interactive while the dialog is
       open. The click that opened the dialog cannot also confirm it. */
    inputBlocked = !wasOpen;
    int cancel = drawButton("Cancel", 310, 390, 210, 44);
    int confirm = drawDangerButton(resetAll ? "Reset All Data" : "Clear Transactions",
                                   550, 390, 240, 44);
    if (cancel)
        pendingReset = RESET_NONE;
    else if (confirm)
    {
        if (resetData(app, resetAll))
        {
            clearFields(app);
            app->screen = SCREEN_DASHBOARD;
        }
        pendingReset = RESET_NONE;
    }
}

#ifdef DISTRIBUTION_BUILD
int prepareUserStorage(void);
#endif

int main(void)
{
#ifdef DISTRIBUTION_BUILD
    if (!prepareUserStorage()) return 1;
#endif
    AppData app = {0};
    initializeApp(&app);

    InitWindow(1100, 650, "Student Budget Management System");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        int dialogWasOpen = pendingReset != RESET_NONE;
        inputBlocked = dialogWasOpen;
        if (app.screen != SCREEN_REPORTS) app.reportFocus = -1;
        if (!dialogWasOpen &&
            (app.screen == SCREEN_INCOME || app.screen == SCREEN_EXPENSE ||
             app.screen == SCREEN_BUDGET))
            handleTextInput(&app);
        calculateBalance(&app);

        BeginDrawing();
        ClearBackground((Color){ 246, 248, 246, 255 });
        drawSidebar(&app);

        /* Shift the main content to the right of the sidebar. */
        Camera2D contentCamera = {0};
        contentCamera.offset = (Vector2){220.0f, 0.0f};
        contentCamera.target = (Vector2){0.0f, 0.0f};
        contentCamera.zoom = 1.0f;
        setContentInputMode(1);
        BeginMode2D(contentCamera);

        switch (app.screen)
        {
            case SCREEN_DASHBOARD: drawDashboard(&app); break;
            case SCREEN_INCOME: drawIncomeForm(&app); break;
            case SCREEN_EXPENSE: drawExpenseForm(&app); break;
            case SCREEN_TRANSACTIONS: viewTransactions(&app); break;
            case SCREEN_BUDGET: drawBudgetForm(&app); break;
            case SCREEN_REPORTS: drawReportsPage(&app); break;
        }

        EndMode2D();
        setContentInputMode(0);

        if (app.statusTimer > 0)
        {
            app.statusTimer -= GetFrameTime();
            DrawRectangle(240, 600, 820, 32, (Color){ 225, 241, 228, 255 });
            DrawText(app.status, 252, 608, 16, DARKGREEN);
        }

        if (pendingReset != RESET_NONE)
            drawResetDialog(&app, dialogWasOpen);

        EndDrawing();
    }

    saveTransactions(&app);
    saveBudget(&app);
    CloseWindow();
    return 0;
}
