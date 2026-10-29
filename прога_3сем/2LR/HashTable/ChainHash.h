#pragma once
#include <string>

struct ChainNode {
    int key; 
    std::string value;
    ChainNode* prev;
    ChainNode* next;
};

struct ChainTable {
    ChainNode** id;
    int size;
    int count;
    int type;
};

void ChainInit(ChainTable* ht, int size, int type = 0);
bool ChainInsert (ChainTable* ht, int key, const std::string& value);
ChainNode* chainFind (ChainTable* ht, int key);
bool chainRemove (ChainTable* ht, int key);
void chainClear (ChainTable* ht);