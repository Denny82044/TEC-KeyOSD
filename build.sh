#!/bin/sh
# Builds KeyOSD.exe (64-bit Windows) on Ubuntu
set -e
cd "$(dirname "$0")"
x86_64-w64-mingw32-windres -I icons src/res.rc res.o
x86_64-w64-mingw32-g++ -O2 -s -municode -mwindows -static src/osd.cpp res.o -o KeyOSD.exe -lgdiplus -lgdi32 -lole32 -lshell32 -ladvapi32
rm res.o
echo "Built KeyOSD.exe"
