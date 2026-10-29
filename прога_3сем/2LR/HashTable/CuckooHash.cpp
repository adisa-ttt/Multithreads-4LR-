#include "CuckooHash.h"
#include "murmur3.h"
#include "foldFunc.h"
#include <string>
using namespace std;

static const int MAX_KICKS = 30;

static int hash1(CuckooTable* ht, int key) {
    if (ht->type == HASH_FOLD) return foldFunc(key, ht->size);
    return (int)(murmur3_32((unsigned int)key, ht->seed1) % (unsigned int)ht->size);
}

static int hash2(CuckooTable* ht, int key) {
    if (ht->type == HASH_FOLD) return foldFunc(key+1, ht->size);
    return (int)(murmur3_32((unsigned int)key, ht->seed2) % (unsigned int)ht->size);
}

static unsigned int nextSeed(unsigned int s) {
    return s*1664525U + 1013904223U;
} 

static void allocTables(CuckooTable* t, int size) {
    t->t1 = new CuckooCell[size]();
    t->t2 = new CuckooCell[size]();
    t->size = size;
} 

static bool placeInto(CuckooTable* t, int key, const string& value) {
    std::string currentValue = value;
    for (int i = 0; i < MAX_KICKS; i++) {
        CuckooCell& c1 = t->t1[hash1(t, key)];
        if (!c1.used) {
            c1.key = key;
            c1.value = move(currentValue);
            c1.used = true;
            return true;
        }
        swap(key, c1.key);
        swap(currentValue, c1.value);
        t->kicks++;

        CuckooCell& c2 = t->t2[hash2(t, key)];
        if (!c2.used) {
            c2.key = key;
            c2.value = move(currentValue);
            c2.used = true;
            return true;
        }
        swap(key, c2.key);
        swap(currentValue, c2.value);
        t->kicks++;
    }
    return false;
}

static void rehash(CuckooTable* ht) {
    int old_size = ht->size;
    int new_size = old_size*2;

    CuckooCell* old_t1 = ht->t1;
    CuckooCell* old_t2 = ht->t2;

    ht->seed1 = nextSeed(ht->seed1);
    ht->seed2 = nextSeed(ht->seed2);

    allocTables(ht, new_size);
    ht->count = 0;

    for (int i = 0; i < old_size; i++) {
        if (old_t1[i].used) {
            placeInto(ht, old_t1[i].key, old_t1[i].value);
            ht->count++;
        }
        if (old_t2[i].used) {
            placeInto(ht, old_t2[i].key, old_t2[i].value);
            ht->count++;
        }
    }
    delete[] old_t1;
    delete[] old_t2;
}

void CuckooInit(CuckooTable* ht, int size, int type){
    ht->t1 = nullptr;
    ht->t2 = nullptr;
    ht->count = 0;
    ht->size = 0;
    ht->seed1 = 0x9E3779B9U;
    ht->seed2 = 0x85EBCA6BU;
    ht->type = type;
    ht->kicks = 0;

    allocTables(ht, size);
}

bool CuckooInsert(CuckooTable* ht, int key, const std::string& value) {
    CuckooCell* found = CuckooFind(ht, key);
    if (found != nullptr) {
        found->value = value;
        return false;}
    if (ht->count*2 >= ht->size) {
        rehash(ht);}
    if (!placeInto(ht, key, value)) {
        rehash(ht);
        if (!placeInto(ht, key, value)) {
            return false;}}
    ht->count++;
    return true;
}

CuckooCell* CuckooFind(CuckooTable* ht, int key) {
    if (ht->t1 == nullptr) return nullptr;

    int idx1 = hash1(ht, key);
    if (ht->t1[idx1].used && ht->t1[idx1].key == key) {
        return &ht->t1[idx1];}
    
    int idx2 = hash2(ht, key);
    if (ht->t2[idx2].used && ht->t2[idx2].key == key) {
        return &ht->t2[idx2];}

    return nullptr;
}

bool CuckooRemove(CuckooTable* ht, int key) {
    CuckooCell* del = CuckooFind(ht, key);
    if (del != nullptr) {
        del->used = false;
        del->value.clear();
        ht->count--;
        return true;
    }
    return false;
}

void CuckooClear(CuckooTable* ht) {
    if (ht->t1 != nullptr) delete[] ht->t1;
    if (ht->t2 != nullptr) delete[] ht->t2;
    ht->t1 = nullptr;
    ht->t2 = nullptr;
    ht->size = 0;
    ht->count = 0;
}