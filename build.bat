@echo off
rem Builds KeyOSD.exe on Windows (needs g++ and windres on PATH)
cd /d "%~dp0"
where g++ >nul 2>nul || (echo g++ not found. See README.md & pause & exit /b 1)
windres -I icons src/res.rc res.o || (pause & exit /b 1)
g++ -O2 -s -municode -mwindows -static src/osd.cpp res.o -o KeyOSD.exe -lgdiplus -lgdi32 -lole32 -lshell32 -ladvapi32 || (pause & exit /b 1)
del res.o
echo Built KeyOSD.exe
pause
