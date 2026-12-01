#!/usr/bin/env bash
# 零依赖构建：只需要 g++（C++17），不依赖 cmake / make
set -euo pipefail

CXX="${CXX:-g++}"
FLAGS="-std=c++17 -O2 -Wall -Wextra -Isrc"

mkdir -p build

echo "==> 编译测试"
"$CXX" $FLAGS tests/test_db.cc src/db.cc -o build/test_db

echo "==> 编译基准"
"$CXX" $FLAGS bench/bench_memtable.cc src/db.cc -o build/bench_memtable

echo "==> 完成：build/test_db  build/bench_memtable"
