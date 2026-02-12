@echo off
echo Building EXE Version...

windres resources.rc -o resources.o
if %errorlevel% neq 0 (
    echo Error compiling resources!
    pause
    exit /b
)

g++ -o StartupManager.exe main.cpp resources.o -luser32 -ladvapi32 -lcomctl32 -lshell32 -lshlwapi -lcomdlg32 -mwindows

if %errorlevel% equ 0 (
    echo Successfully created: StartupManager.exe
) else (
    echo Error compiling EXE!
)

pause