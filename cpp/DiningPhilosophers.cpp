#include "DiningPhilosophers.h"
#include "Common.h"
#include <condition_variable>
#include <deque>
#include <iomanip>
#include <mutex>
#include <thread>
namespace lab {
DiningResult dine(int count,int rounds,int thinkMs,int eatMs) {
    require(count>=2 && count<=32 && rounds>=1 && rounds<=1000 && thinkMs>=0 && thinkMs<=100 && eatMs>=0 && eatMs<=100,"Неверные параметры философов");
    DiningResult result; result.meals.resize(count); result.events.reserve(std::size_t(count)*rounds*4);
    std::vector<int> owners(count,-1); std::mutex mutex; std::condition_variable changed;
    std::deque<int> queue; unsigned ticket=0;
    std::vector<std::thread> threads; threads.reserve(count); const auto start=Clock::now();
    for(int id=0;id<count;++id) threads.emplace_back([&,id]{
        const int left=id,right=(id+1)%count;
        for(int round=1;round<=rounds;++round) {
            { std::lock_guard<std::mutex> guard(mutex); result.events.push_back({id,round,0,0}); }
            std::this_thread::sleep_for(std::chrono::milliseconds(thinkMs));
            unsigned ownTicket;
            {
                std::unique_lock<std::mutex> guard(mutex);
                ownTicket=ticket++; queue.push_back(id); result.events.push_back({id,round,1,ownTicket});
                // Строгий FIFO: новые запросы не могут обойти голову очереди.
                changed.wait(guard,[&]{return queue.front()==id && owners[left]<0 && owners[right]<0;});
                owners[left]=owners[right]=id; queue.pop_front();
                result.events.push_back({id,round,2,ownTicket});
            }
            changed.notify_all(); // Следующая пара несмежных вилок тоже может быть доступна.
            std::this_thread::sleep_for(std::chrono::milliseconds(eatMs));
            {
                std::lock_guard<std::mutex> guard(mutex);
                owners[left]=owners[right]=-1; ++result.meals[id];
                result.events.push_back({id,round,0,ownTicket});
            }
            changed.notify_all();
        }
    });
    for(auto& thread:threads) thread.join(); result.ms=milliseconds(start); return result;
}
void validateDining(const DiningResult& result,int count,int rounds) {
    require(int(result.meals.size())==count,"Неверное число философов");
    std::vector<int> states(count,0),owners(count,-1),meals(count,0); unsigned expected=0;
    for(const auto& e:result.events) {
        require(e.philosopher>=0 && e.philosopher<count,"Неверный философ"); const int id=e.philosopher,right=(id+1)%count;
        if(e.state==1) require(states[id]==0,"Ожидание из неверного состояния");
        else if(e.state==2) {
            require(states[id]==1 && owners[id]<0 && owners[right]<0,"Одновременное использование вилки");
            require(e.ticket==expected++,"Нарушен FIFO"); owners[id]=owners[right]=id;
        } else {
            require(e.state==0,"Неизвестное состояние");
            if(states[id]==2){require(owners[id]==id && owners[right]==id,"Неверный владелец");owners[id]=owners[right]=-1;++meals[id];}
            else require(states[id]==0,"Незавершённое ожидание");
        }
        states[id]=e.state;
    }
    require(result.events.size()==std::size_t(count)*rounds*4,"Потеря переходов");
    for(int id=0;id<count;++id) require(meals[id]==rounds && result.meals[id]==rounds && states[id]==0 && owners[id]<0,"Философ не завершил все циклы");
}
void philosophersTask() {
    const int n=number("Число философов [2..32]:",2,32), rounds=number("Приёмов пищи [1..1000]:",1,1000);
    const int think=number("Размышление, мс [0..100]:",0,100),eat=number("Еда, мс [0..100]:",0,100);
    const auto result=dine(n,rounds,think,eat); validateDining(result,n,rounds);
    const char* names[]={"THINK","WAIT","EAT"};
    std::cout<<"FIFO waiter; обе вилки выдаются одновременно\n";
    const std::size_t shown=std::min(std::size_t(24),result.events.size());
    for(std::size_t i=0;i<shown;++i){const auto& e=result.events[i];std::cout<<"P"<<e.philosopher<<" round="<<e.round<<" "<<names[e.state];if(e.state!=0)std::cout<<" ticket="<<e.ticket;std::cout<<"\n";}
    if(shown<result.events.size())std::cout<<"... всего переходов "<<result.events.size()<<"\n";
    std::cout<<"MEALS ";for(int id=0;id<n;++id)std::cout<<"P"<<id<<"="<<result.meals[id]<<" ";
    std::cout<<"\nFORKS=FREE FIFO=OK CHECK=OK TIME_MS="<<std::fixed<<std::setprecision(6)<<result.ms<<"\n";
}
}
