#include "workers.h"
#include <chrono>
#include <exception>
#include <functional>
#include <future>
#include <iostream>
#include <string_view>
#include <thread>
using namespace std;

int main(int argc, char* argv[]) {
    const string_view mode = argc == 2 ? argv[1] : "";

    if (mode != "readers" && mode != "writers") {
        cerr << "Запуск: ./readers_writers readers|writers\n";
        return 1;
    }

    const auto priority = mode == "readers"
        ? AccessPriority::Readers
        : AccessPriority::Writers;

    ReadersWritersLock access(priority);
    int value = 5;

    using chrono::milliseconds;

    try {
        auto firstReader = async(
            launch::async, readerTask,
            ref(access), cref(value), 1, milliseconds(400)
        );

        this_thread::sleep_for(milliseconds(50));

        auto firstwriter = async(
            launch::async, writerTask,
            ref(access), ref(value), 1, 5, milliseconds(100)
        );

        this_thread::sleep_for(milliseconds(50));

        auto secondReader = async(
            launch::async, readerTask,
            ref(access), cref(value), 2, milliseconds(100)
        );

        auto secondwriter = async(
            launch::async, writerTask,
            ref(access), ref(value), 2, 10, milliseconds(100)
        );

        auto treeReader = async(
            launch::async, readerTask,
            ref(access), cref(value), 3, milliseconds(100)
        );

        auto fourReader = async(
            launch::async, readerTask,
            ref(access), cref(value), 4, milliseconds(100)
        );

        auto treewriter = async(
            launch::async, writerTask,
            ref(access), ref(value), 3, 5, milliseconds(100)
        );

        auto fiveReader = async(
            launch::async, readerTask,
            ref(access), cref(value), 5, milliseconds(100)
        );

        firstReader.get();
        firstwriter.get();
        secondReader.get();
        secondwriter.get();
        treeReader.get();
        fourReader.get();
        treewriter.get();
        fiveReader.get();

        cout << "Итоговое значение: " << value << '\n';
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}

/*
g++ -pthread main.cpp workers.cpp readers_writers.cpp -o readers_writers

./readers_writers readers
./readers_writers writers
*/