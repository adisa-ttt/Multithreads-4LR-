#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "race.h"
using namespace std;
using Clock = chrono::steady_clock;

class BinarySemaphore {
public:
    void lock() {
        unique_lock lock(mutex_);
        availableChanged_.wait(lock, [this] { return available_; });
        available_ = false;
    }

    void unlock() {
        {
            lock_guard lock(mutex_);
            available_ = true;
        }
        availableChanged_.notify_one();
    }

private:
    mutex mutex_;
    condition_variable availableChanged_;
    bool available_ = true;
};

template <bool YieldWhileWaiting>
class SpinMutex {
public:
    void lock() {
        unsigned attempts = 0;
        while (locked_.test_and_set(memory_order_acquire)) {
            if constexpr (YieldWhileWaiting) {
                if (attempts < 16) {
                    ++attempts;
                } else {
                    this_thread::yield();
                }
            }
        }
    }

    void unlock() {
        locked_.clear(memory_order_release);
    }

private:
    atomic_flag locked_ = ATOMIC_FLAG_INIT;
};

template <typename Lock>
class LockedScore {
public:
    void add(unsigned char symbol) {
        lock_guard lock(lock_);
        sum_ += symbol;
    }

    uint64_t totalAfterJoin() const { return sum_; }

private:
    Lock lock_;
    uint64_t sum_ = 0;
};

class BarrierScore {
public:
    explicit BarrierScore(size_t participants) : participants_(participants) {}

    void add(unsigned char symbol) {
        unique_lock lock(mutex_);
        const auto phase = phase_;
        sum_ += symbol;
        if (++arrived_ == participants_) {
            arrived_ = 0;
            ++phase_;
            lock.unlock();
            nextPhase_.notify_all();
        } else {
            nextPhase_.wait(lock, [this, phase] { return phase_ != phase; });
        }
    }

    uint64_t totalAfterJoin() const { return sum_; }

private:
    const size_t participants_;
    mutex mutex_;
    condition_variable nextPhase_;
    size_t arrived_ = 0;
    size_t phase_ = 0;
    uint64_t sum_ = 0;
};

class MonitorScore {
public:
    explicit MonitorScore(size_t expectedSymbols) : remaining_(expectedSymbols) {}

    void add(unsigned char symbol) {
        lock_guard lock(mutex_);
        sum_ += symbol;
        if (--remaining_ == 0) {
            complete_.notify_one();
        }
    }

    void waitUntilComplete() {
        unique_lock lock(mutex_);
        complete_.wait(lock, [this] { return remaining_ == 0; });
    }

    uint64_t totalAfterJoin() const { return sum_; }

private:
    mutex mutex_;
    condition_variable complete_;
    size_t remaining_;
    uint64_t sum_ = 0;
};


array<RaceResult, 6> runAllModes(
    const vector<string>& input,
    uint64_t expectedSum
) {
    const auto threadCount = input.size();
    const auto totalSymbols = threadCount * input.front().size();

    LockedScore<mutex> mutex;
    LockedScore<BinarySemaphore> semaphore;
    BarrierScore barrier(threadCount);
    LockedScore<SpinMutex<false>> spinLock;
    LockedScore<SpinMutex<true>> spinWait;
    MonitorScore monitor(totalSymbols);

    return {
        runRace("Mutex", mutex, input, expectedSum),
        runRace("Semaphore", semaphore, input, expectedSum),
        runRace("Barrier", barrier, input, expectedSum),
        runRace("SpinLock", spinLock, input, expectedSum),
        runRace("SpinWait", spinWait, input, expectedSum),
        runRace("Monitor", monitor, input, expectedSum),
    };
}