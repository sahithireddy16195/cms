@echo off
cd /d "%~dp0"
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 main.c -o college.exe
if errorlevel 1 exit /b 1
echo Build completed. Run college.exe
