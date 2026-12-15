#include "StudentPerformance.h"
#include "Common.h"
#include <iomanip>
#include <thread>
namespace lab {
bool operator==(Performance a, Performance b) { return a.sum==b.sum && a.count==b.count; }
std::vector<Student> generateStudents(int size, std::uint32_t seed) {
    require(size>=0 && size<=500000 && seed!=0,"Неверный размер массива или seed");
    std::vector<Student> data; data.reserve(size);
    const std::vector<std::string> subjects={"Программирование","Математика","Физика","История"};
    for(int i=0;i<size;++i) {
        Student student{"Студент "+std::to_string(i+1),"АБ-"+std::to_string(521+nextRandom(seed)%3),{}};
        student.sessions.reserve(8);
        for(int semester=1;semester<=2;++semester) for(const auto& subject:subjects)
            student.sessions.push_back({semester,subject,int(2+nextRandom(seed)%4)});
        data.push_back(std::move(student));
    }
    return data;
}
namespace {
Performance range(const std::vector<Student>& data,const std::string& group,int semester,std::size_t first,std::size_t last) {
    Performance answer;
    for(auto i=first;i<last;++i) if(data[i].group==group)
        for(const auto& result:data[i].sessions) if(result.semester==semester) {
            answer.sum+=result.grade; ++answer.count;
        }
    return answer;
}
void queryCheck(const std::string& group,int semester) {
    require(!group.empty() && group.size()<=512 && semester>=1 && semester<=12,"Неверная группа или семестр");
}
}
Performance sequential(const std::vector<Student>& data,const std::string& group,int semester) {
    queryCheck(group,semester); return range(data,group,semester,0,data.size());
}
Performance parallel(const std::vector<Student>& data,const std::string& group,int semester,int workers) {
    queryCheck(group,semester); require(workers>=1 && workers<=64,"Работников должно быть от 1 до 64");
    if(data.empty()) return {};
    const auto p=std::min(std::size_t(workers),data.size());
    std::vector<Performance> partial(p); std::vector<std::thread> threads; threads.reserve(p);
    for(std::size_t id=0;id<p;++id) threads.emplace_back([&,id] {
        partial[id]=range(data,group,semester,data.size()*id/p,data.size()*(id+1)/p);
    });
    for(auto& thread:threads) thread.join();
    Performance result; for(auto value:partial) {result.sum+=value.sum; result.count+=value.count;}
    return result;
}
void studentsTask() {
    const int mode=number("Данные: 1 - ручной ввод, 2 - генерация:",1,2);
    const int n=number("Число студентов [0..500000]:",0,500000);
    const int workers=number("Число работников [1..64]:",1,64);
    std::vector<Student> data;
    if(mode==2) data=generateStudents(n);
    else {
        data.reserve(n); std::size_t total=0;
        for(int i=0;i<n;++i) {
            Student student; student.fullName=text("ФИО студента:"); student.group=text("Группа:");
            const int k=number("Число результатов сессий [0..100]:",0,100);
            total+=k; require(total<=4000000,"Превышено 4 млн результатов"); student.sessions.reserve(k);
            for(int j=0;j<k;++j) {
                SessionResult result; result.semester=number("Семестр [1..12]:",1,12);
                result.discipline=text("Дисциплина:"); result.grade=number("Оценка [2..5]:",2,5);
                student.sessions.push_back(std::move(result));
            }
            data.push_back(std::move(student));
        }
    }
    const auto group=text("Группа для запроса:"); const int semester=number("Семестр для запроса [1..12]:",1,12);
    const int repeats=number("Повторов измерения [1..20]:",1,20);
    Performance seq, par; std::vector<double> seqTimes,parTimes;
    (void)sequential(data,group,semester); (void)parallel(data,group,semester,workers);
    auto measureSeq=[&]{auto start=Clock::now();seq=sequential(data,group,semester);seqTimes.push_back(milliseconds(start));};
    auto measurePar=[&]{auto start=Clock::now();par=parallel(data,group,semester,workers);parTimes.push_back(milliseconds(start));};
    for(int i=0;i<repeats;++i) {
        if(i%2==0){measureSeq();measurePar();}else{measurePar();measureSeq();}
        require(seq==par,"Последовательный и параллельный результаты различаются");
    }
    const double ts=median(seqTimes),tp=median(parTimes);
    std::cout<<"N="<<n<<" P="<<workers<<" ACTIVE="<<std::min(std::size_t(workers),data.size())
             <<" GROUP="<<group<<" SEMESTER="<<semester<<"\n"<<std::fixed<<std::setprecision(6);
    std::cout<<"SEQ SUM="<<seq.sum<<" COUNT="<<seq.count<<" MEDIAN_MS="<<ts<<"\n";
    std::cout<<"PAR SUM="<<par.sum<<" COUNT="<<par.count<<" MEDIAN_MS="<<tp<<"\n";
    if(seq.count) std::cout<<"AVERAGE="<<double(seq.sum)/seq.count<<"\n";
    else std::cout<<"NO_DATA: нет экзаменационных оценок; среднее не определено.\n";
    std::cout<<"MATCH=YES SPEEDUP=";if(tp>0)std::cout<<ts/tp;else std::cout<<"UNDEFINED";std::cout<<"\n";
}
}
