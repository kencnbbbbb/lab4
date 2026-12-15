#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
language="${1:-cpp}"
if [ "$#" -gt 0 ]; then shift; fi
mkdir -p bin .cache/go-build
case "$language" in
 cpp)
  "${CXX:-clang++}" -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread cpp/main.cpp cpp/RaceCondition.cpp cpp/StudentPerformance.cpp cpp/DiningPhilosophers.cpp -o bin/lab4_cpp
  exec ./bin/lab4_cpp "$@" ;;
 debug)
  "${CXX:-clang++}" -std=c++17 -O0 -g -Wall -Wextra -Wpedantic -pthread cpp/main.cpp cpp/RaceCondition.cpp cpp/StudentPerformance.cpp cpp/DiningPhilosophers.cpp -o bin/lab4_cpp_debug ;;
 go)
  export GOCACHE="$PWD/.cache/go-build"
  (cd go && go build -o ../bin/lab4_go .)
  exec ./bin/lab4_go "$@" ;;
 build)
  "${CXX:-clang++}" -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread cpp/main.cpp cpp/RaceCondition.cpp cpp/StudentPerformance.cpp cpp/DiningPhilosophers.cpp -o bin/lab4_cpp
  export GOCACHE="$PWD/.cache/go-build"
  (cd go && go build -o ../bin/lab4_go .) ;;
 *) echo 'Использование: bash run.sh [cpp|go|build|debug] [1|2|3]'; exit 2 ;;
esac
