#include "Common.h"
#include "RaceCondition.h"
#include "StudentPerformance.h"
#include "DiningPhilosophers.h"
#include <iomanip>
int main(int argc,char** argv) {
    try {
        if(argc==3 && std::string(argv[1])=="--kernel") {
            const auto lanes=lab::makeLanes(4,1000); auto result=lab::runRace(argv[2],lanes);lab::validateRace(result,lanes);
            std::cout<<"OK events="<<result.events.size()<<" internal_ms="<<std::fixed<<std::setprecision(6)<<result.ms<<"\n";return 0;
        }
        auto run=[](int choice){if(choice==1)lab::raceTask();else if(choice==2)lab::studentsTask();else lab::philosophersTask();};
        if(argc==2) {std::string value=argv[1];lab::require(value=="1"||value=="2"||value=="3","Использование: lab4_cpp [1|2|3] или --kernel MODE");run(value[0]-'0');return 0;}
        lab::require(argc==1,"Неверные аргументы");
        for(;;){int choice=lab::number("ЛР4 — Беляков Максим, АБ-522\n1 — гонка ASCII\n2 — успеваемость (вариант 5)\n3 — философы (вариант 2)\n0 — выход",0,3);if(choice==0)break;run(choice);}
        return 0;
    } catch(const std::exception& error) {std::cerr<<"Ошибка: "<<error.what()<<"\n";return 2;}
}
