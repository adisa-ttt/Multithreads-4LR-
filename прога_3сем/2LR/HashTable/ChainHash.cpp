#include "ChainHash.h"
#include "foldFunc.h"
#include <string>

using namespace std;

void ChainInit (ChainTable* ht, int size, int hashType) {
    ht->id = nullptr;
    ht->size = 0;
    ht->count = 0;
    ht->type = hashType;
    
    ht->id = new ChainNode*[size];
    for (int i = 0; i < size; i++) {
        ht->id[i] = nullptr;}
    ht->size = size;
}

static int hashKey (const ChainTable* ht, int key) {
    if (ht->type == HASH_FOLD) return foldFunc(key, ht->size);
    return ((key % ht->size) + ht->size) % ht->size;
}

static void rehash (ChainTable* ht) {
    int old_size = ht->size;
    int new_size = old_size*2;

    ChainNode** new_id = new ChainNode*[new_size];
    for (int i = 0; i < new_size; ++i) {
        new_id[i] = nullptr;
    }
    ChainNode** old_id = ht->id;
    ht->id = new_id;
    ht->size = new_size;
    for (int i = 0; i < old_size; ++i) {
        ChainNode* el = old_id[i];
        while (el != nullptr) {
            ChainNode* next = el->next;
            int idx = hashKey(ht, el->key);
            el->prev = nullptr;
            el->next = ht->id[idx];
            if (ht->id[idx] != nullptr) {
                ht->id[idx]->prev = el;}
            ht->id[idx] = el;
            el = next;
        }
    }
    delete[] old_id;
}

bool ChainInsert (ChainTable* ht, int key, const std::string& value) {
    if (ht->id == nullptr) return false;
    int idx = hashKey(ht, key);
    for (ChainNode* n = ht->id[idx]; n != nullptr; n = n->next) {
        if (n->key == key) {
            n->value = value;
            return false;
        }
    }
    ChainNode* node = new ChainNode{key, value, nullptr, ht->id[idx]};
    if (ht->id[idx] != nullptr) ht->id[idx]->prev = node;
    ht->id[idx] = node;
    ht->count++;

    if (ht->count > ht->size) {
        rehash(ht);
    }
    return true;
}

ChainNode* chainFind (ChainTable* ht, int key) {
    if (ht->id == nullptr) return nullptr;
    for (ChainNode* n = ht->id[hashKey(ht,key)]; n != nullptr; n = n->next) {
        if (n->key == key) return n;}
    return nullptr;
}

bool chainRemove (ChainTable* ht, int key) {
    ChainNode* del = chainFind(ht, key);
    if (del == nullptr) return false;
    if (del->prev != nullptr) del->prev->next = del->next;
    else ht->id[hashKey(ht, key)] = del->next;
    if (del->next != nullptr) del->next->prev = del->prev;
    delete del;
    ht->count--;
    return true;
}

void chainClear (ChainTable* ht) {
    if (ht->id != nullptr) {
        for (int i = 0; i < ht->size; ++i) {
            ChainNode* n = ht->id[i];
            while (n != nullptr) {
                ChainNode* next = n->next;
                delete n;
                n = next;
            }
        }
        delete[] ht->id;
    }
    ht->id = nullptr;
    ht->count = 0;
    ht->size = 0;
}