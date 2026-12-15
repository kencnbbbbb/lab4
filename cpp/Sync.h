#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
namespace lab {
// C++17 не содержит std::semaphore и std::barrier.
class Semaphore {
    std::mutex mutex_; std::condition_variable changed_; int permits_ = 1;
public:
    void lock() {
        std::unique_lock<std::mutex> guard(mutex_);
        changed_.wait(guard, [&]{ return permits_ > 0; }); --permits_;
    }
    void unlock() {
        { std::lock_guard<std::mutex> guard(mutex_); ++permits_; }
        changed_.notify_one();
    }
};
class Barrier {
    std::mutex mutex_; std::condition_variable changed_;
    const int size_; int arrived_ = 0; unsigned generation_ = 0;
public:
    explicit Barrier(int size): size_(size) {}
    void wait() {
        std::unique_lock<std::mutex> guard(mutex_); const auto current = generation_;
        if (++arrived_ == size_) {
            arrived_ = 0; ++generation_; changed_.notify_all();
        } else changed_.wait(guard, [&]{ return generation_ != current; });
    }
};
class SpinLock {
    std::atomic_flag busy_ = ATOMIC_FLAG_INIT;
public:
    void lock() { while (busy_.test_and_set(std::memory_order_acquire)) {} }
    void unlock() { busy_.clear(std::memory_order_release); }
};
class SpinWait {
    std::atomic_flag busy_ = ATOMIC_FLAG_INIT;
public:
    void lock() {
        unsigned failures = 0;
        while (busy_.test_and_set(std::memory_order_acquire)) {
            if (++failures < 16) continue;
            if (failures < 32) std::this_thread::yield();
            else std::this_thread::sleep_for(std::chrono::microseconds(1));
        }
    }
    void unlock() { busy_.clear(std::memory_order_release); }
};
}
