@echo off
cd /d "%~dp0"
gcc main.c src\app.c src\dashboard.c src\income.c src\expenses.c src\transaction.c src\budget.c src\reports.c src\storage.c -Iinclude -IC:\msys64\ucrt64\include -LC:\msys64\ucrt64\lib -lraylib -lopengl32 -lgdi32 -lwinmm -lm -o budget_app.exe
if errorlevel 1 (
    echo Build failed. Verify GCC and raylib are installed.
    exit /b 1
)
echo Build successful. Run budget_app.exe.
