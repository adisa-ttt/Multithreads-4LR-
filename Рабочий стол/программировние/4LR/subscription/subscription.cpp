#include "subscription.h"
#include <future>
#include <stdexcept>
#include <vector>
using namespace std;

Date::Date(int d, int m, int y) : day_(d), mounth_(m), year_(y) {
    
    const bool leapYear = y % 400 == 0 || (y % 4 == 0 && y % 100 != 0);
    int maxDay = 31;
    if (m == 2) {
        maxDay = leapYear ? 29 : 28;
    } else if (m == 4 || m == 6 || m == 9 || m == 11) {
        maxDay = 30;
    } 

    if (d < 1 || d > maxDay || (y < 1 || y > 9999 || m < 1 || m > 12)) {
        throw invalid_argument("Некорекктная дата");
    }
    
    const int daysBeforeMounth[] {
        0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    const int previousYears = y-1;
    const int leapDays = previousYears/4 - previousYears/100 + previousYears/400;
    const int plusDay = leapYear && m>2 ? 1 : 0;

    dayNum_ = 365*previousYears+leapDays + daysBeforeMounth[m-1]+plusDay+d-1;
}

subscription::subscription(subscriptionData data) : data_(std::move(data)) {
    if (data_.FIO.empty()) {
        throw invalid_argument("Введите ФИО владельца");
    }

    if (data_.period <= 0) {
        throw invalid_argument("Срок должен быть больше нуля");
    }
}

const subscriptionData& subscription::data() const noexcept {
    return data_;
}

bool subscription::wasPurchasedBetween(const Date& from, const Date& to) const {
    const int start = from.dauNumber();
    const int end = to.dauNumber();

    if (start > end) {
        throw invalid_argument("Начало периода позже его конца");
    }

    const int purchase = data_.purchase.dauNumber();
    return start <= purchase && purchase <= end;
}

bool subscription::isExpiredOn(const Date& checkDate) const {
    const int daysPassed = checkDate.dauNumber() - data_.purchase.dauNumber();
    return daysPassed >= data_.period;
}

bool subscription::matches(const Date& from, const Date& to, const Date& checkDate) const {
    return wasPurchasedBetween(from, to) && isExpiredOn(checkDate);
}

vector<size_t> findExpiredOne(const vector<subscription>& subs, size_t begin
                            , size_t end, const Date& from, const Date& to, const Date& check) {

    if (begin>end || end > subs.size()) {
        throw out_of_range("Неккоректные границы участка");
    }
    if (from.dauNumber() > to.dauNumber()) {
        throw invalid_argument("Начала периода позже его конца");
    }
    vector<size_t> matches;
    for (size_t i = begin; i < end; ++i) {
        if (subs[i].matches(from, to, check)) {
            matches.push_back(i);
        }
    }
    return matches;
}

vector<size_t> findExpiredParallel(const vector<subscription>& subs, size_t threadCount
                                    , const Date& from, const Date& to, const Date& check){


    if (threadCount == 0) {
        throw invalid_argument("Кол-во потоков должно быть больше 0");
    }
    if (subs.empty()) {
        return findExpiredOne(subs, 0, 0, from, to, check);
    }
    size_t workers = min(threadCount, subs.size());
    size_t chunkSize = subs.size() / workers;
    size_t remainder = subs.size() % workers;

    vector<future<vector<size_t>>> tasks;
    tasks.reserve(workers);
    size_t begin = 0;

    for (size_t worker = 0; worker < workers; ++worker) {
        const size_t end = begin + chunkSize + (worker<remainder ? 1 : 0);
        tasks.push_back(async(launch::async, [&, begin, end] {
            return findExpiredOne(subs, begin, end, from, to, check);
        }));
        begin = end;
    }

    vector<size_t> matches;
    for (auto& task : tasks){
        const auto part = task.get();
        matches.insert(matches.end(), part.begin(), part.end());
    }
    return matches;
}