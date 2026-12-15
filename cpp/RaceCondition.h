#pragma once
#include <string>
#include <vector>
namespace lab {
struct Event { int worker; int step; char symbol; };
struct RaceResult { double ms; std::vector<Event> events; };
const std::vector<std::string>& raceModes();
std::vector<std::string> makeLanes(int participants, int length);
RaceResult runRace(const std::string& mode, const std::vector<std::string>& lanes);
void validateRace(const RaceResult& result, const std::vector<std::string>& lanes);
void raceTask();
}
