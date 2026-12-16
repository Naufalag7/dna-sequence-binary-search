@echo off
rem Run from the project folder. Needs g++ (MSYS2 MinGW-w64) on the PATH.
set FLAGS=-std=c++17 -O2 -fno-optimize-sibling-calls -Wall -Wextra -static -Iinclude

g++ %FLAGS% src/main.cpp src/BinarySearch.cpp src/DataLoader.cpp src/Benchmark.cpp -o dna_search.exe || exit /b 1
g++ %FLAGS% tests/test_binary_search.cpp src/BinarySearch.cpp src/DataLoader.cpp -o run_tests.exe || exit /b 1
run_tests.exe || exit /b 1

echo.
echo Build and tests OK.
echo   Application:  dna_search.exe
echo   Benchmark:    dna_search.exe --benchmark data results
echo   Graphs:       python tools/plot_benchmark.py
