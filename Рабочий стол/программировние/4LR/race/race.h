#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;

struct RaceResult {
    const char* name;
    Clock::duration elapsed;
    size_t firstThread;
};

array<RaceResult, 6> runAllModes(const vector<string>& input, uint64_t expectedSum);

class Stopwatch {
public:
    void start() {
        startedAt_ = Clock::now();
    }

    void stopAt(Clock::time_point finishedAt) {
        elapsed_ = finishedAt - startedAt_;
    }

    Clock::duration elapsed() const {
        return elapsed_;
    }

private:
    Clock::time_point startedAt_{};
    Clock::duration elapsed_{};
};

class StartGate {
public:
    bool waitForStart() {
        unique_lock lock(mutex_);
        ++ready_;
        readyChanged_.notify_one();
        startChanged_.wait(lock, [this] { return started_ || cancelled_; });
        return started_;
    }

    void start(size_t threadCount, Stopwatch& stopwatch) {
        unique_lock lock(mutex_);
        readyChanged_.wait(lock, [this, threadCount] {
            return ready_ == threadCount;
        });

        stopwatch.start();
        started_ = true;
        lock.unlock();
        startChanged_.notify_all();
    }

    void cancel() {
        {
            lock_guard lock(mutex_);
            cancelled_ = true;
        }
        startChanged_.notify_all();
    }

private:
    mutex mutex_;
    condition_variable readyChanged_;
    condition_variable startChanged_;
    size_t ready_ = 0;
    bool started_ = false;
    bool cancelled_ = false;
};

template <typename Score>
RaceResult runRace(const char* name, Score& score, const vector<string>& input
                    , uint64_t expectedSum) {
    StartGate gate;
    vector<Clock::time_point> finishTimes(input.size());
    vector<thread> threads;
    threads.reserve(input.size());

    try {
        for (size_t i = 0; i < input.size(); ++i) {
            threads.emplace_back([&, i] {
                if (!gate.waitForStart()) {
                    return;
                }
                for (unsigned char symbol : input[i]) {
                    score.add(symbol);
                }
                finishTimes[i] = Clock::now();
            });
        }
    } catch (...) {
        gate.cancel();
        for (auto& thread : threads) {
            thread.join();
        }
        throw;
    }

    class MonitorScore;
    Stopwatch stopwatch;
    gate.start(input.size(), stopwatch);
    if constexpr (is_same_v<Score, MonitorScore>) {
        score.waitUntilComplete();
    }
    for (auto& thread : threads) {
        thread.join();
    }

    if (score.totalAfterJoin() != expectedSum) {
        throw runtime_error(string(name) + ": неверная контрольная сумма");
    }

    const auto [first, last] = minmax_element(finishTimes.begin(), finishTimes.end());
    stopwatch.stopAt(*last);
    return {name,stopwatch.elapsed(),static_cast<size_t>(first - finishTimes.begin()) + 1};
}

