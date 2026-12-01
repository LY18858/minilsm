@echo off
REM Zero-dependency build: only needs g++ (C++17)
setlocal
set CXX=g++
set FLAGS=-std=c++17 -O2 -Wall -Wextra -Isrc

if not exist build mkdir build

echo ==^> Building tests
%CXX% %FLAGS% tests\test_db.cc src\db.cc -o build\test_db.exe
if errorlevel 1 exit /b 1

echo ==^> Building benchmark
%CXX% %FLAGS% bench\bench_memtable.cc src\db.cc -o build\bench_memtable.exe
if errorlevel 1 exit /b 1

echo ==^> Done: build\test_db.exe  build\bench_memtable.exe
endlocal
