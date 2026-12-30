@echo off
cd /d "%~dp0"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
gcc main.c db.c modules.c reports.c -o lms.exe -IC:/msys64/ucrt64/include/mariadb -lmariadb -lcomctl32 -lgdi32 -mwindows
if errorlevel 1 (pause & exit /b 1)
start "" lms.exe
