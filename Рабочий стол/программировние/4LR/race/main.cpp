#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
#include "race.h"
using namespace std;
using Clock = chrono::steady_clock;

double toMilliseconds(Clock::duration time) {
    return chrono::duration<double, milli>(time).count();
}

void runBenchmark(const vector<string>& input, uint64_t expectedSum) {
    constexpr size_t repetitions = 7;

    const auto warmup = runAllModes(input, expectedSum);
    array<array<Clock::duration, repetitions>, warmup.size()> samples{};

    for (size_t repeat = 0; repeat < repetitions; ++repeat) {
        const auto results = runAllModes(input, expectedSum);

        for (size_t mode = 0; mode < results.size(); ++mode) {
            samples[mode][repeat] = results[mode].elapsed;
        }
    }

    cout << "Потоков: " << input.size()
            << ", символов на поток: " << input.front().size() << '\n';
    cout << repetitions << " замеров на режим, время в мс\n";
    cout << "Режим           Мин.      Медиана       Макс.\n";
    cout << fixed << setprecision(3);

    for (size_t mode = 0; mode < samples.size(); ++mode) {
        auto& times = samples[mode];
        sort(times.begin(), times.end());

        cout << left << setw(11) << warmup[mode].name
                << right << setw(10) << toMilliseconds(times.front())
                << setw(13) << toMilliseconds(times[times.size() / 2])
                << setw(12) << toMilliseconds(times.back()) << '\n';
    }
}

size_t readPositive(string_view text, size_t limit, const char* label) {
    size_t value = 0;
    const auto end = text.data() + text.size();
    const auto [next, error] = from_chars(text.data(), end, value);
    if (error != errc{} || next != end || value == 0 || value > limit) {
        throw invalid_argument(string(label) + " должно быть от 1 до " +to_string(limit));
    }
    return value;
}

int main(int argc, char* argv[]) {
    try {
        const bool benchmarkMode = argc == 4 && string_view(argv[3]) == "--bench";

        if (argc > 4 || (argc == 4 && !benchmarkMode)) {
            throw invalid_argument(
                "Запуск: ./main [потоки] [кол-во_символов_на_поток] [--bench]");
        }
        const size_t threadCount = argc > 1 ? readPositive(argv[1], 64, "Число потоков") : 4;
        const size_t symbolsPerThread = argc > 2 ? readPositive(argv[2], 100000, "Число символов") : 10000;

        mt19937 generator(1);
        uniform_int_distribution<int> ascii(33, 126);
        vector<string> input(threadCount, string(symbolsPerThread, ' '));
        uint64_t expectedSum = 0;
        for (auto& line : input) {
            for (char& symbol : line) {
                symbol = static_cast<char>(ascii(generator));
                expectedSum += static_cast<unsigned char>(symbol);
            }
        }

        if (benchmarkMode) {
            runBenchmark(input, expectedSum);
            return 0;
        }

        auto results = runAllModes(input, expectedSum);
        stable_sort(results.begin(), results.end(), [](const auto& a, const auto& b) {
            return a.elapsed < b.elapsed;
        });

        cout << "Потоков: " << threadCount << ", символов на поток: " << symbolsPerThread << '\n';
        const size_t previewCount = min<size_t>(threadCount, 4);

        cout << "\nМесто  Примитив        Время, мс   Первый поток\n";
        cout << fixed << setprecision(6);
        for (size_t i = 0; i < results.size(); ++i) {
            const auto& result = results[i];
            const double milliseconds = chrono::duration<double, milli>(result.elapsed).count();
            cout << left << setw(7) << i + 1 << setw(11) << result.name
                    << right << setw(13) << milliseconds << setw(10)
                    << result.firstThread << '\n';
        }
        cout << "\nПобедитель: " << results.front().name << '\n';
        cout << "Контрольная сумма всех режимов: " << expectedSum << '\n';
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
/*
g++ -pthread main.cpp primitives.cpp -o main

./main 2 4     
./main 4 10000  


./main 1 10000 --bench
./main 2 10000 --bench
./main 4 10000 --bench
*/