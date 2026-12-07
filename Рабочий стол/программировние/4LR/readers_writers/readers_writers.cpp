#include "readers_writers.h"
using namespace std;

ReadersWritersLock::ReadersWritersLock(AccessPriority priority) : priority_(priority) {}

void ReadersWritersLock::lock_shared() {//заход читателя
    unique_lock lock(mutex_);
    ++waitingReaders_;

    readersCanEnter_.wait(lock, [this] {
        return !writerActive_ && (priority_ == AccessPriority::Readers || waitingWriters_ == 0);
    });

    --waitingReaders_;
    ++activeReaders_;
}

void ReadersWritersLock::unlock_shared() {//выход читателя
    unique_lock lock(mutex_);
    --activeReaders_;

    if (activeReaders_ == 0 && waitingWriters_ > 0) {
        lock.unlock();
        writersCanEnter_.notify_one();
    }
}

void ReadersWritersLock::lock() {//заход писателя
    unique_lock lock(mutex_);
    ++waitingWriters_;

    writersCanEnter_.wait(lock, [this] {
        return !writerActive_ && activeReaders_ == 0 && (priority_ == AccessPriority::Writers || waitingReaders_ == 0);
    });

    --waitingWriters_;
    writerActive_ = true;
}

void ReadersWritersLock::unlock() {//выход писателя
    unique_lock lock(mutex_);
    writerActive_ = false;

    const bool wakeWriter = waitingWriters_ > 0 && (priority_ == AccessPriority::Writers || waitingReaders_ == 0);
    const bool wakeReaders = waitingReaders_ > 0;

    lock.unlock();

    if (wakeWriter) {
        writersCanEnter_.notify_one();
    } else if (wakeReaders) {
        readersCanEnter_.notify_all();
    }
}