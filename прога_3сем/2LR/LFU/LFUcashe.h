#pragma once
#include "/home/adiss/прога_3сем/2LR/db/double_list.h"
#include "/home/adiss/прога_3сем/2LR/HashTable/ChainHash.h"

struct LFUCash {
    int capacity;
    int size;
    int minFreq;
    int nextId;
    ChainTable index;
    int* keyOf;
    int* valueOf;
    int* freqOf;
    LNode** nodeOf;
    double_linkedList* lists;
    int listsSize;
};

bool lfuInit(LFUCash* c, int capacity);
void lfuSet(LFUCash* c, int key, int value);
bool lfuGet(LFUCash* c, int key, int& value);
void lfuClear(LFUCash* c);