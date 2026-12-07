#include "workers.h"
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <thread>
using namespace std;

static mutex outputMutex;

static void printEvent(const char* role, int id, const string& event) {
    lock_guard guard(outputMutex);
    cout << role << ' ' << id << ' ' << event << '\n';
}

void readerTask(ReadersWritersLock& access, const int& value
                    , int id, chrono::milliseconds workTime) {

    printEvent("--Читатель", id, "запросил доступ");

    shared_lock guard(access);
    printEvent("--Читатель", id, "начал чтение. Значение: " + to_string(value));

    this_thread::sleep_for(workTime);

    printEvent("--Читатель", id, "закончил чтение");
}

void writerTask(ReadersWritersLock& access, int& value, int id
                , int newValue, chrono::milliseconds workTime) {

    printEvent("Писатель", id, "запросил доступ");

    lock_guard guard(access);
    printEvent("Писатель", id, "начал запись");

    this_thread::sleep_for(workTime);
    value += newValue;

    printEvent("Писатель", id, "закончил запись. Новое значение: " + to_string(value));
}