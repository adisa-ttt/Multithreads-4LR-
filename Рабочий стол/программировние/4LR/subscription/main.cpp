#include "subscription.h"
#include <random>
#include <array>
#include <vector>
#include <iostream>
#include <charconv>
#include <chrono>

using namespace std;

vector<subscription> generateSubs(size_t size) {
    const array<string, 5> names = {
        "Иванов Иван Иванович",
        "Петров Пётр Петрович", 
        "Смирнова Мария Андреевна",
        "Сидоров Илья Александрович",
        "Кузнецова Елена Сергеевна"
    };

    mt19937 generator(1);
    uniform_int_distribution<size_t> nameIndex(0, names.size()-1);
    uniform_int_distribution<int> purchaseDay(1, 28);
    uniform_int_distribution<int> purchaseMounth(1, 4);
    uniform_int_distribution<int> durationDays(7, 90);

    vector<subscription> subs;
    subs.reserve(size);
    for (size_t i = 0; i < size; ++i) {
        subs.emplace_back(subscriptionData{
            names[nameIndex(generator)],
            Date{purchaseDay(generator), purchaseMounth(generator), 2025},
            durationDays(generator)
        });
    }

    return subs;
}

size_t readPositive(string_view text, const char* option) {
    size_t value = 0;
    const auto [end, error] = from_chars(
        text.data(), text.data() + text.size(), value
    );

    if (error != errc{} || end != text.data() + text.size() || value == 0) {
        throw invalid_argument(
            string(option) + " требует целое число больше нуля"
        );
    }

    return value;
}

Date readDate(string_view text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        throw invalid_argument("Формат даты: ГГГГ-ММ-ДД");
    }

    const int year = static_cast<int>(readPositive(text.substr(0, 4), "Год"));
    const int month = static_cast<int>(readPositive(text.substr(5, 2), "Месяц"));
    const int day = static_cast<int>(readPositive(text.substr(8, 2), "День"));

    return Date{day, month, year};
}

int main(int argc, char* argv[]) {
    if (argc != 10 || string_view(argv[1]) != "--size" 
        || string_view(argv[3]) != "--threads" 
        || string_view(argv[5]) != "--period" 
        || string_view(argv[8]) != "--check") {
        cerr << "Запуск: ./subscription --size <количество карточек> --threads <количество потоков> --period ГГГГ-ММ-ДД ГГГГ-ММ-ДД --check ГГГГ-ММ-ДД\n";
        return 1;
    }

    try {
        const auto size = readPositive(argv[2], "--size");
        const auto threads = readPositive(argv[4], "--threads");
        const Date from = readDate(argv[6]);
        const Date to = readDate(argv[7]);
        const Date check = readDate(argv[9]);

        if (from.dauNumber() > to.dauNumber()) {
            throw invalid_argument("Начало периода позже его конца");
        }

        const auto subs = generateSubs(size);
        using Clock = chrono::steady_clock;

        const auto oneStart = Clock::now();
        const auto one = findExpiredOne(subs, 0, subs.size(), from, to, check);
        const auto oneEnd = Clock::now();

        const auto parallelStart = Clock::now();
        const auto parallel = findExpiredParallel(subs, threads, from, to, check);
        const auto parallelEnd = Clock::now();

        if (one != parallel) {
            cerr << "Результаты отбора не совпали\n";
            return 1;
        }

        using Milliseconds = chrono::duration<double, milli>;
        cout << "Один поток: " << Milliseconds(oneEnd - oneStart).count() << " мс\n"
                    << "Многопоточная обработка: "
                    << Milliseconds(parallelEnd - parallelStart).count() << " мс\n"
                    << "Найдено карточек: " << one.size() << " из " << subs.size() << '\n';
                    
/*
        for (const auto index : one) {
            const auto& card = subs[index].data();
            const auto& purchase = card.purchase;

            cout << index + 1 << ". " << card.FIO << " | "
                        << purchase.day() << '.' << purchase.mounth() << '.' << purchase.year()
                        << " | срок " << card.period << " дн.\n";
        }*/
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}

/*
g++ -pthread main.cpp subscription.cpp -o subs
./subs --size 20 --threads 2 --period 2025-03-01 2025-03-31 --check 2025-04-10

./subs --size 1000000 --threads 10 --period 2025-03-01 2025-03-31 --check 2025-04-10


*/