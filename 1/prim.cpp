#include "prim.h"
#include <thread>
#include <chrono>


void SpinWait::spin_once() {
    if (count < 10) {
        ++count;
    } else if (count < 20) {
        std::this_thread::yield(); 
        ++count;
    } else {
        std::this_thread::sleep_for(std::chrono::nanoseconds(1));
        count = 0;
    }
}

void SpinWait::reset() { count = 0; }

void SpinLock::lock() {
    while (flag.exchange(true, std::memory_order_acquire)) {
    }
}

void SpinLock::unlock() {
    flag.store(false, std::memory_order_release);
}

void SpinWaitMutex::lock() {
    waiter.reset();
    bool expected = false;
    //если занято, возвращает false.
    while (!locked.compare_exchange_weak(expected, true, std::memory_order_acquire)) {
        expected = false; //сбрасываем ожидаемое значение
        waiter.spin_once(); //используем умную паузу
    }
}

void SpinWaitMutex::unlock() {
    locked.store(false, std::memory_order_release);
}

//Реализация Monitor
void Monitor::enter() {
    std::unique_lock<std::mutex> lock(mtx);
    cv.wait(lock, [this] { return ready; }); 
    ready = false; 
}

void Monitor::exit() {
    std::lock_guard<std::mutex> lock(mtx);
    ready = true; //освобождаем
    cv.notify_one(); 
}

CountingSemaphore::CountingSemaphore(unsigned int initial) : count(initial) {}

void CountingSemaphore::acquire() {
    std::unique_lock<std::mutex> lock(mtx);
    cv.wait(lock, [this] 
        { return count > 0; }
    );
    --count;
}

void CountingSemaphore::release() {
    std::lock_guard<std::mutex> lock(mtx);
    ++count;
    cv.notify_one();
}

void Barrier::arrive_and_wait() {
    arrived.fetch_add(1, std::memory_order_relaxed);
    
    while (arrived.load(std::memory_order_acquire) < total) {} 
}