#pragma once
#include <condition_variable>
#include <cstddef>
#include <mutex>
using namespace std;

enum class AccessPriority {
    Readers,
    Writers
};

class ReadersWritersLock {
public:
    explicit ReadersWritersLock(AccessPriority priority);

    void lock_shared();
    void unlock_shared();

    void lock();
    void unlock();

private:
    const AccessPriority priority_;
    mutex mutex_;
    condition_variable readersCanEnter_;
    condition_variable writersCanEnter_;

    size_t activeReaders_ = 0;
    size_t waitingReaders_ = 0;
    size_t waitingWriters_ = 0;
    bool writerActive_ = false;
};