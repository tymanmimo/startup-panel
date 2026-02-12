@echo off
echo Building CPL Version...

windres resources.rc -o resources.o
if %errorlevel% neq 0 (
    echo Error compiling resources!
    pause
    exit /b
)

g++ -o StartupManager.cpl main.cpp resources.o -shared -luser32 -ladvapi32 -lcomctl32 -lshell32 -lshlwapi -lcomdlg32 -mwindows

if %errorlevel% equ 0 (
    echo Successfully created: StartupManager.cpl
) else (
    echo Error compiling CPL!
)

pause