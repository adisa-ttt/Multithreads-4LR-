#include "LFUcashe.h"

using namespace std;

static const int MAX_CAPACITY = 1000000;

static void unlink(double_linkedList* dll, LNode* node) {
    if (node->prev != nullptr) node->prev->next = node->next;
    else dll->head = node->next;
    if (node->next != nullptr) node->next->prev = node->prev;
    else dll->tail = node->prev;
    node->prev = nullptr;
    node->next = nullptr;
}

static void appendNode(double_linkedList* dll, LNode* node) {
    node->prev = dll->tail;
    node->next = nullptr;
    if (dll->tail != nullptr) dll->tail->next = node;
    else dll->head = node;
    dll->tail = node;
}

static void extensionLists(LFUCash*c, int freq) {
    if (freq < c->listsSize) return;
    int newSize = c->listsSize*2;
    if (newSize <= freq) newSize = freq+1;
    double_linkedList* bigger = new double_linkedList[newSize];
    for (int i = 0; i < c->listsSize; i++) bigger[i] = c->lists[i];
    for (int i = c->listsSize; i < newSize; i++) Linit(&bigger[i]);
    delete[] c->lists;
    c->lists = bigger;
    c->listsSize = newSize;
}

static void touch(LFUCash* c, int id) {
    int f = c->freqOf[id];
    extensionLists(c, f+1);
    unlink(&c->lists[f], c->nodeOf[id]);
    appendNode(&c->lists[f+1], c->nodeOf[id]);
    c->freqOf[id] = f+1;
    if (c->minFreq == f && Lempty(&c->lists[f])) c->minFreq = f+1;
}

bool lfuInit(LFUCash* c, int capacity) {
    c->capacity = 0;
    c->size = 0;
    c->minFreq = 1;
    c->nextId = 0;
    c->index.id = nullptr;
    c->index.count = 0;
    c->index.size = 0;
    c->index.type = 0;
    c->keyOf = nullptr;
    c->valueOf = nullptr;
    c->nodeOf = nullptr;
    c->freqOf = nullptr;
    c->lists = nullptr;
    c->listsSize = 0;
    if (capacity < 0 || capacity > MAX_CAPACITY) return false;

    ChainInit(&c->index, 8);
    c->keyOf = new int[capacity];
    c->valueOf = new int[capacity];
    c->nodeOf = new LNode*[capacity];
    c->freqOf = new int[capacity];
    c->lists = new double_linkedList[4];
    c->listsSize = 4;
    for (int i = 0; i < 4; i++) Linit(&c->lists[i]);
    c->capacity = capacity;
    return true;
}

void lfuSet(LFUCash* c, int key, int value) {
    if (c->capacity == 0) return;

    int id;
    ChainNode* found = chainFind(&c->index, key);
    if (found != nullptr) {
        id = stoi(found->value);
        c->valueOf[id] = value;
        touch(c, id);
        return;
    }

    LNode* node = new LNode{string(), nullptr, nullptr};
    LNode* victim = nullptr;
    if (c->size < c->capacity) {
        id = c->nextId;}
    else {
        victim = c->lists[c->minFreq].head;
        id = stoi(victim->data);}
    try {
        ChainInsert(&c->index, key, to_string(id));
    } catch (...) {
        chainRemove(&c->index, key);
        delete node;
        throw;
    }

    if (victim != nullptr) {
        chainRemove(&c->index, c->keyOf[id]);
        unlink(&c->lists[c->minFreq], victim);
        delete victim;
    } else {
        c->nextId++;
        c->size++;
    }
    node->data = to_string(id);
    c->keyOf[id] = key;
    c->valueOf[id] = value;
    c->freqOf[id] = 1;
    c->nodeOf[id] = node;
    appendNode(&c->lists[1], node);
    c->minFreq = 1;
}

bool lfuGet(LFUCash* c, int key, int& value) {
    if (c->capacity == 0) return false;
    ChainNode* found = chainFind(&c->index, key);
    if (found == nullptr) return false;
    int id = stoi(found->value);
    value = c->valueOf[id];
    touch(c, id);
    return true;
}

void lfuClear(LFUCash* c) {
    chainClear(&c->index);
    if (c->lists != nullptr) {
        for (int i = 0; i < c->listsSize; i++) Lclear(&c->lists[i]);
    }
    delete[] c->lists;
    delete[] c->keyOf;
    delete[] c->valueOf;
    delete[] c->freqOf;
    delete[] c->nodeOf;
    c->lists = nullptr;
    c->keyOf = nullptr;
    c->valueOf = nullptr;
    c->freqOf = nullptr;
    c->nodeOf = nullptr;
    c->listsSize = 0;
    c->capacity = 0;
    c->size = 0;
    c->nextId = 0;
}