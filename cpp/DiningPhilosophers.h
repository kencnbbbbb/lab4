#pragma once
#include <vector>
namespace lab {
struct DiningEvent { int philosopher; int round; int state; unsigned ticket; }; // 0 THINK, 1 WAIT, 2 EAT
struct DiningResult { std::vector<int> meals; std::vector<DiningEvent> events; double ms; };
DiningResult dine(int count,int rounds,int thinkMs,int eatMs);
void validateDining(const DiningResult& result,int count,int rounds);
void philosophersTask();
}
