@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1
if not defined UCRT64_BIN set "UCRT64_BIN=C:\msys64\ucrt64\bin"
set "PATH=%UCRT64_BIN%;%PATH%"
for %%T in (gcc.exe objdump.exe windres.exe) do (
  if not exist "%UCRT64_BIN%\%%T" (
    echo Missing %UCRT64_BIN%\%%T
    goto fail
  )
)
if not defined ISCC_PATH for %%V in (7 6) do (
  for %%P in ("%ProgramFiles%" "%ProgramFiles(x86)%" "%LOCALAPPDATA%\Programs") do (
    if not defined ISCC_PATH if exist "%%~P\Inno Setup %%V\ISCC.exe" set "ISCC_PATH=%%~P\Inno Setup %%V\ISCC.exe"
    if not defined ISCC_PATH for /d %%D in ("%%~P\Inno Setup %%V*") do if exist "%%~D\ISCC.exe" set "ISCC_PATH=%%~D\ISCC.exe"
  )
)
if not defined ISCC_PATH for %%F in (ISCC.exe) do set "ISCC_PATH=%%~$PATH:F"
if not exist "%ISCC_PATH%" (
  echo Inno Setup compiler not found. Install Inno Setup 7 or set ISCC_PATH to ISCC.exe.
  goto fail
)
if not exist build mkdir build
if not exist dist mkdir dist
if exist build\package (
  ren build\package "previous-%RANDOM%-%RANDOM%" || goto fail
)
mkdir build\package || goto fail
echo [1/4] Compiling the application icon
"%UCRT64_BIN%\windres.exe" installer/icon.rc -O coff -o build/icon.o || goto fail
echo [2/4] Compiling Student Budget Manager
"%UCRT64_BIN%\gcc.exe" main.c installer/profile.c src/app.c src/dashboard.c src/income.c src/expenses.c src/transaction.c src/budget.c src/reports.c src/storage.c build/icon.o -std=c11 -O2 -DDISTRIBUTION_BUILD -Iinclude -mwindows -static-libgcc -o build/package/StudentBudgetManager.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lshell32 -lm || goto fail
echo [3/4] Checking runtime dependencies
call :scan StudentBudgetManager.exe || goto fail
for %%L in (raylib glfw glfw3 gcc-libs libwinpthread winpthreads mingw-w64) do (
  if exist "%UCRT64_BIN%\..\share\licenses\%%L\" (
    xcopy "%UCRT64_BIN%\..\share\licenses\%%L\*" "build\package\licenses\%%L\" /E /I /Y >nul || goto fail
  )
)
copy /y "installer\User-Guide.txt" "build\package\" >nul || goto fail
echo [4/4] Building Windows installer
"%ISCC_PATH%" "installer\setup.iss" || goto fail
if not exist "dist\StudentBudgetManagerSetup.exe" goto fail
echo Success! Open dist\StudentBudgetManagerSetup.exe
start "" explorer.exe "%CD%\dist"
pause
exit /b 0

:scan
setlocal
"%UCRT64_BIN%\objdump.exe" -p "build\package\%~1" > "build\%~1.imports" || exit /b 1
for /f "tokens=1,2,3" %%A in (build\%~1.imports) do (
  if /i "%%A"=="DLL" if /i "%%B"=="Name:" (
    call :includeDLL "%%C" || exit /b 1
  )
)
exit /b 0

:includeDLL
setlocal
set "dll=%~1"
if /i "%dll:~0,7%"=="api-ms-" exit /b 0
if /i "%dll:~0,7%"=="ext-ms-" exit /b 0
if exist "build\package\%dll%" exit /b 0
if exist "%SystemRoot%\System32\%dll%" exit /b 0
if not exist "%UCRT64_BIN%\%dll%" (
  echo Missing runtime DLL %dll%
  exit /b 1
)
echo Including %dll%
copy /y "%UCRT64_BIN%\%dll%" "build\package\%dll%" >nul || exit /b 1
call :scan "%dll%" || exit /b 1
exit /b 0

:fail
echo Build stopped. Check the error above.
pause
exit /b 1
