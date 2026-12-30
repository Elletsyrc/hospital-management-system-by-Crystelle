@echo off
set INC=C:\msys64\ucrt64\include\mariadb
gcc src\main.c src\data.c src\access.c src\records.c src\reports.c -I"%INC%" -o hms.exe -mwindows -lmariadb -lcomctl32 -lgdi32
if errorlevel 1 (pause) else (start hms.exe)
