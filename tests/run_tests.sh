#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash run.sh build
mkdir -p bin .cache/go-build
export GOCACHE="$PWD/.cache/go-build"
"${CXX:-clang++}" -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread -Icpp tests/cpp_tests.cpp cpp/RaceCondition.cpp cpp/StudentPerformance.cpp cpp/DiningPhilosophers.cpp -o bin/lab4_tests
./bin/lab4_tests
(cd go && go test -race -v -timeout 120s ./... && go vet ./...)
python3 tests/integration.py
