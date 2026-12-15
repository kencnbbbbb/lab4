#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace lab {
struct SessionResult { int semester; std::string discipline; int grade; };
struct Student { std::string fullName; std::string group; std::vector<SessionResult> sessions; };
struct Performance { std::int64_t sum = 0; std::int64_t count = 0; };
bool operator==(Performance a, Performance b);
std::vector<Student> generateStudents(int size, std::uint32_t seed = 42);
Performance sequential(const std::vector<Student>& data,const std::string& group,int semester);
Performance parallel(const std::vector<Student>& data,const std::string& group,int semester,int workers);
void studentsTask();
}
