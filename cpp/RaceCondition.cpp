#include "RaceCondition.h"
#include "Common.h"
#include "Sync.h"
#include <iomanip>
#include <mutex>
#include <thread>
namespace lab {
namespace {
// Монитор объединяет журнал и единственный синхронизированный метод записи.
class JournalMonitor {
    std::mutex mutex_; std::vector<Event>& events_;
public:
    explicit JournalMonitor(std::vector<Event>& events): events_(events) {}
    void append(Event event) {
        std::lock_guard<std::mutex> guard(mutex_); events_.push_back(event);
    }
};
}
const std::vector<std::string>& raceModes() {
    static const std::vector<std::string> modes = {"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"};
    return modes;
}
std::vector<std::string> makeLanes(int participants, int length) {
    require(participants >= 1 && participants <= 64 && length >= 1 && length <= 100000 &&
            1LL*participants*length <= 2000000, "Неверный размер гонки (не более 2 млн событий)");
    std::uint32_t seed = 42; std::vector<std::string> lanes(participants, std::string(length, ' '));
    for (auto& lane : lanes) for (char& c : lane) c = char(33 + nextRandom(seed)%94);
    return lanes;
}
RaceResult runRace(const std::string& mode, const std::vector<std::string>& lanes) {
    require(std::find(raceModes().begin(), raceModes().end(), mode) != raceModes().end(), "Неизвестный примитив");
    require(!lanes.empty() && lanes.size() <= 64 && !lanes[0].empty(), "Пустая гонка");
    const int p = int(lanes.size()), length = int(lanes[0].size());
    for (const auto& lane: lanes) require(int(lane.size()) == length, "Дорожки разной длины");
    require(length <= 100000 && 1LL*p*length <= 2000000, "Слишком много событий");
    RaceResult result{}; result.events.reserve(std::size_t(p)*length);
    std::vector<Event> slots(p); std::mutex mutex; Semaphore semaphore;
    SpinLock spin; SpinWait adaptive; JournalMonitor monitor(result.events);
    Barrier start(p), phase(p); std::vector<std::thread> workers; workers.reserve(p);
    // Время включает создание работников, общий старт, работу и join.
    const auto begin = Clock::now();
    for (int id = 0; id < p; ++id) workers.emplace_back([&, id] {
        start.wait();
        for (int step = 0; step < length; ++step) {
            const Event event{id, step, lanes[id][step]};
            if (mode == "Barrier") {
                slots[id] = event; phase.wait();
                if (id == 0) for (const auto& ready : slots) result.events.push_back(ready);
                phase.wait(); // Не перезаписывать ячейки до окончания чтения.
            } else if (mode == "Mutex") {
                std::lock_guard<std::mutex> guard(mutex); result.events.push_back(event);
            } else if (mode == "Semaphore") {
                std::lock_guard<Semaphore> guard(semaphore); result.events.push_back(event);
            } else if (mode == "SpinLock") {
                std::lock_guard<SpinLock> guard(spin); result.events.push_back(event);
            } else if (mode == "SpinWait") {
                std::lock_guard<SpinWait> guard(adaptive); result.events.push_back(event);
            } else monitor.append(event);
        }
    });
    for (auto& worker: workers) worker.join(); result.ms = milliseconds(begin);
    return result;
}
void validateRace(const RaceResult& result, const std::vector<std::string>& lanes) {
    require(!lanes.empty(), "Нет дорожек");
    require(result.events.size() == lanes.size()*lanes[0].size(), "Потеря событий");
    std::vector<int> next(lanes.size(),0);
    for (const auto& event: result.events) {
        require(event.worker >= 0 && std::size_t(event.worker) < lanes.size(), "Неверный участник");
        const auto id=event.worker;
        require(event.step == next[id] && std::size_t(event.step)<lanes[id].size(), "Нарушен порядок событий");
        require(event.symbol == lanes[id][event.step], "Повреждение символа"); ++next[id];
    }
}
void raceTask() {
    const int p = number("Число участников [1..64]:",1,64);
    const int length = number("Символов на дорожку [1..100000]:",1,100000);
    const int repeats = number("Повторов [1..20]:",1,20);
    const auto lanes = makeLanes(p,length);
    std::cout << "Дорожки ASCII (префикс до 48 символов), seed=42:\n";
    for(int id=0;id<p;++id) std::cout << "P"<<id<<" |"<<lanes[id].substr(0,48)<<"|\n";
    std::cout << "MODE       MEDIAN_MS     MIN_MS        MAX_MS        EVENTS CHECK\n" << std::fixed << std::setprecision(6);
    for(const auto& mode: raceModes()) {
        auto warm = runRace(mode,lanes); validateRace(warm,lanes);
        std::vector<double> times; RaceResult last;
        for(int k=0;k<repeats;++k) {
            last=runRace(mode,lanes); validateRace(last,lanes); times.push_back(last.ms);
        }
        std::cout<<std::left<<std::setw(11)<<mode<<std::setw(14)<<median(times)
                 <<std::setw(14)<<*std::min_element(times.begin(),times.end())
                 <<std::setw(14)<<*std::max_element(times.begin(),times.end())
                 <<last.events.size()<<" OK\n";
        if(length<=32 && p<=8) {
            std::cout<<"TRACE "; for(const auto& e:last.events) std::cout<<"P"<<e.worker<<":"<<e.symbol<<" ";
            std::cout<<"\nFINISH "; for(const auto& e:last.events) if(e.step==length-1) std::cout<<"P"<<e.worker<<" ";
            std::cout<<"\n";
        }
    }
    std::cout<<"Все события и порядок каждой дорожки проверены.\n";
}
}
