#include "Common.h"
#include "RaceCondition.h"
#include "StudentPerformance.h"
#include "DiningPhilosophers.h"
#include <functional>
using namespace lab;
int main(){
 try{
    int checks=0;
    auto rejects=[&](const std::function<void()>& f){bool thrown=false;try{f();}catch(const std::exception&){thrown=true;}require(thrown,"Некорректный аргумент принят");++checks;};
    for(int p:{1,2,4,8})for(const auto& mode:raceModes()){
        auto lanes=makeLanes(p,37);auto result=runRace(mode,lanes);validateRace(result,lanes);++checks;
    }
    auto lanes=makeLanes(2,3);auto bad=runRace("Mutex",lanes);bad.events.pop_back();rejects([&]{validateRace(bad,lanes);});
    bad=runRace("Mutex",lanes);bad.events[0].symbol=' ';rejects([&]{validateRace(bad,lanes);});
    rejects([&]{makeLanes(0,1);});rejects([&]{makeLanes(64,100000);});rejects([&]{runRace("unknown",lanes);});
    std::vector<Student> sample={
      {"Иванов Иван","АБ-522",{{1,"Программирование",5},{1,"Математика",4},{2,"Физика",2}}},
      {"Петров Пётр","АБ-522",{{1,"Физика",3}}},
      {"Сидорова Анна","АБ-521",{{1,"Программирование",2}}},
      {"Смирнова Ольга","АБ-522",{}}
    };
    require(sequential(sample,"АБ-522",1)==Performance{12,3},"Неверное среднее");++checks;
    for(int p:{1,2,8,64}){require(parallel(sample,"АБ-522",1,p)==Performance{12,3},"Ручной пример");++checks;}
    require(parallel({},"АБ-522",1,4)==Performance{},"Пустой массив");++checks;
    require(parallel(sample,"нет",1,4)==Performance{},"Нет группы");++checks;
    require(parallel(sample,"АБ-522",12,4)==Performance{},"Нет семестра");++checks;
    // Не усредняем средние студентов: (5+4+3)/3=4, а не (4.5+3)/2.
    for(unsigned seed=1;seed<=20;++seed){
        auto data=generateStudents(101+seed,seed);Performance reference;
        for(const auto& s:data)for(const auto& e:s.sessions)if(s.group=="АБ-522"&&e.semester==1){reference.sum+=e.grade;++reference.count;}
        require(sequential(data,"АБ-522",1)==reference,"Случайный последовательный пример");
        require(parallel(data,"АБ-522",1,7)==reference,"Остаток разбиения");++checks;
    }
    rejects([&]{parallel(sample,"АБ-522",1,0);});rejects([&]{parallel(sample,"АБ-522",0,4);});rejects([&]{generateStudents(-1);});
    for(int n:{2,3,5,8,32})for(int rounds:{1,7,30}){auto d=dine(n,rounds,0,0);validateDining(d,n,rounds);++checks;}
    auto d=dine(5,3,1,1);validateDining(d,5,3);++checks;
    d.meals[0]=0;rejects([&]{validateDining(d,5,3);});
    rejects([&]{dine(1,1,0,0);});rejects([&]{dine(5,0,0,0);});
    std::cout<<"C++ CHECKS="<<checks<<" PASS; race, students, philosophers\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
