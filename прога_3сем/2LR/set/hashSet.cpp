#include <vector>
#include "hashSet.h"

struct SetNode {
    int key;
    SetNode* prev;
    SetNode* next;
};

struct SetTable {
    SetNode** id;
    int size;
    int count;
};

static const int START_SIZE = 8;
static const int MAX_SIZE = 1 << 29;

static SetTable* create(int size) {
    SetTable* ht = new SetTable;
    ht->size = size;
    ht->id = nullptr;
    ht->count = 0;

    ht->id = new SetNode*[size];
    for (int i = 0; i < size; ++i) {
        ht->id[i] = nullptr;}
    return ht;
}

static int hashKey(const SetTable* ht, int key) {
    return ((key % ht->size) + ht->size) % ht->size;
}

static void rehash(SetTable* ht) {
    if(ht->size > MAX_SIZE/2) return;

    int old_size = ht->size;
    int new_size = old_size*2;
    SetNode** new_id = new SetNode*[new_size];
    for(int i = 0; i < new_size; ++i) {
        new_id[i] = nullptr;}
    SetNode**  old_id = ht->id;
    ht->id = new_id;
    ht->size = new_size;
    for (int i = 0; i < old_size; ++i) {
        SetNode* element = old_id[i];
        while(element != nullptr){
            SetNode* next = element->next;
            int idx = hashKey(ht, element->key);
            element->prev = nullptr;
            element->next = ht->id[idx];
            if(ht->id[idx] != nullptr) {
                ht->id[idx]->prev = element;}
            ht->id[idx] = element;
            element = next;
        }
    }
    delete[] old_id;
}

static SetNode* find(SetTable* ht, int key) {
    for (SetNode* n = ht->id[hashKey(ht, key)]; n != nullptr; n = n->next) {
        if(n->key == key) return n;}
    return nullptr;
}

static bool insert(SetTable* ht, int key) {
    if(find(ht, key) != nullptr) return false;
    int idx = hashKey(ht, key);
    SetNode* node = new SetNode{key, nullptr, ht->id[idx]};
    if(ht->id[idx] != nullptr) ht->id[idx]->prev = node;
    ht->id[idx] = node;
    ht->count++;
    if(ht->count > ht->size) {
        try { rehash(ht); }
        catch (const std::bad_alloc&) {}
    }
    return true;
}

static bool remove(SetTable* ht, int key) {
    SetNode* del = find(ht, key);
    if (del == nullptr) return false;
    if (del->prev != nullptr) del->prev->next = del->next;
    else ht->id[hashKey(ht, key)] = del->next;
    if (del->next != nullptr) del->next->prev = del->prev;
    delete del;
    ht->count--;
    return true;
}

void Hinit(HashSet* set) {
    set->table = nullptr;
    set->table = create(START_SIZE);
}

bool Hadd(HashSet* set, int key) {
    if (set == nullptr || set->table == nullptr) return false;
    return insert(set->table, key);
}

bool Hdel(HashSet* set, int key) {
    if (set == nullptr || set->table == nullptr) return false;
    return remove(set->table, key);
}

bool H_at(HashSet* set, int key) {
    if (set == nullptr || set->table == nullptr) return false;
    return find(set->table, key) != nullptr;
}

int Hsize(HashSet* set) {
    if (set == nullptr || set->table == nullptr) return 0;
    return set->table->count;
}

std::vector<int> Hget(HashSet* set) {
    std::vector<int> result;
    if (set == nullptr || set->table == nullptr) return result;
    SetTable* ht = set->table;
    for (int i = 0; i < ht->size; ++i) {
        for (SetNode* n = ht->id[i]; n != nullptr; n = n->next) {
            result.push_back(n->key);}
    }
    return result;

}

void Hclear(HashSet* set) {
    if (set == nullptr || set->table == nullptr) return;
    SetTable* ht = set->table;
    for (int i = 0; i < ht->size; ++i) {
        SetNode* n = ht->id[i];
        while (n != nullptr) {
            SetNode* next = n->next;
            delete n;
            n = next;
        }
    }
    delete[] ht->id;
    delete ht;
    set->table =  nullptr;
}