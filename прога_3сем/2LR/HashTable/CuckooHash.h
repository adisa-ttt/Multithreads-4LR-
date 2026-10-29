#pragma once
#include <string>

struct CuckooCell {
    int key;
    std::string value;
    bool used = false;
};

struct CuckooTable {
    CuckooCell* t1;
    CuckooCell* t2;
    int size;
    int count;
    unsigned int seed1;
    unsigned int seed2;
    int kicks;
    int type;
};

void CuckooInit(CuckooTable* ht, int size, int type);
bool CuckooInsert(CuckooTable* ht, int key, const std::string& value);
CuckooCell* CuckooFind(CuckooTable* ht, int key);
bool CuckooRemove(CuckooTable* ht, int key);
void CuckooClear(CuckooTable* ht);