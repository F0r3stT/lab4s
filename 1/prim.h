#pragma once

#include <atomic>
#include <mutex>
#include <condition_variable>


class SpinWait {
    int count = 0;
public:
    void spin_once();
    void reset();
};

class SpinLock {
    std::atomic<bool> flag{false};
public:
    void lock();
    void unlock();
};

class SpinWaitMutex {
    std::atomic<bool> locked{false};
    SpinWait waiter;
public:
    void lock();
    void unlock();
};

struct Monitor {
    std::mutex mtx;
    std::condition_variable cv;
    bool ready = true; // Условие входа
    void enter();
    void exit();
};

class CountingSemaphore {
    std::mutex mtx;
    std::condition_variable cv;
    unsigned int count;
public:
    explicit CountingSemaphore(unsigned int initial = 1);
    void acquire(); // Захватить (уменьшить счетчик)
    void release(); // Освободить (увеличить счетчик)
};


class Barrier {
    std::atomic<int> arrived{0}; // Сколько потоков уже пришло
    const int total;             // Сколько всего ждем
public:
    explicit Barrier(int count) : total(count) {}
    void arrive_and_wait();
};