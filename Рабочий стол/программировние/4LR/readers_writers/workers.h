#pragma once
#include "readers_writers.h"
#include <chrono>
using namespace std;
void readerTask(ReadersWritersLock& access, const int& value
                    , int id, chrono::milliseconds workTime);

void writerTask(ReadersWritersLock& access, int& value, int id
                    , int newValue, chrono::milliseconds workTime);