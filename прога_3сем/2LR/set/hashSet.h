#pragma once
#include <vector>
struct SetTable;

struct HashSet {
    SetTable* table;
};

void Hinit(HashSet* set);
bool Hadd(HashSet* set, int key);
bool Hdel(HashSet* set, int key);     
bool H_at(HashSet* set, int key); 
int Hsize(HashSet* set);
std::vector<int> Hget(HashSet* set);
void Hclear(HashSet* set);