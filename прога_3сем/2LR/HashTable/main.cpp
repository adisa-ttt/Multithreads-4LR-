#include <iostream>
#include <string>
#include <chrono>
#include "ChainHash.h"
#include "CuckooHash.h"
#include "foldFunc.h"

using namespace std;

void testChainHash() {
    cout << "\tchain method" << endl;
    
    //тест с обычной функ
    ChainTable ht1;
    ChainInit(&ht1, 10, 0);
    
    ChainInsert(&ht1, 10, "adisa");
    ChainInsert(&ht1, 20, "kate");
    ChainInsert(&ht1, 30, "diana");
    
    ChainNode* found = chainFind(&ht1, 20);
    if (found) {
        cout << "found: " << found->key << " -> " << found->value << endl;
    }
    
    chainRemove(&ht1, 20);
    found = chainFind(&ht1, 20);
    cout << "after removal 20: " << (found ? "found" : "not found") << endl;
    
    chainClear(&ht1);
    
    //тес с методом свертки
    ChainTable ht2;
    ChainInit(&ht2, 10, 1);  
    
    ChainInsert(&ht2, 523456795, "value");
    found = chainFind(&ht2, 523456795);
    if (found) {
        cout << "fold test: " << found->key << " -> " << found->value << endl;
    }
    
    chainClear(&ht2);
}

void testCuckooHash() {
    cout << "\n\tcuckoo method " << endl;
    
    //тест с обычной хеш функ
    CuckooTable ht1;
    CuckooInit(&ht1, 10, 0); 
    
    CuckooInsert(&ht1, 10, "adisa");
    CuckooInsert(&ht1, 20, "kate");
    CuckooInsert(&ht1, 30, "diana");
    
    CuckooCell* found = CuckooFind(&ht1, 20);
    if (found) {
        cout << "found: " << found->key << " -> " << found->value << endl;
    }
    
    CuckooRemove(&ht1, 20);
    found = CuckooFind(&ht1, 20);
    cout << "after removal 20: " << (found ? "found" : "found") << endl;
    
    CuckooClear(&ht1);
    
    //тес с методом сверкти
    CuckooTable ht2;
    CuckooInit(&ht2, 10, 1); 
    
    CuckooInsert(&ht2, 523456795, "value");
    found = CuckooFind(&ht2, 523456795);
    if (found) {
        cout << "fold test: " << found->key << " -> " << found->value << endl;
    }
    
    CuckooClear(&ht2);
}

//эмпирический анализ
void performanceTest() {
    cout << "\n\tempirical analysis" << endl;
    
    const int N = 10000;
    
    //цепочеки
    ChainTable chainHt;
    ChainInit(&chainHt, 100, 0);
    auto start = chrono::high_resolution_clock::now();
    for (int i = 0; i < N; i++) {
        ChainInsert(&chainHt, i, "value" + to_string(i));
    }
    auto end = chrono::high_resolution_clock::now();
    auto chain_time = chrono::duration_cast<chrono::microseconds>(end - start).count();
    cout << "chains (insert " << N << " elements): " << chain_time << " mcs" << endl;
    chainClear(&chainHt);
    
    //кукушки
    CuckooTable cuckooHt;
    CuckooInit(&cuckooHt, 100, 0);
    start = chrono::high_resolution_clock::now();
    for (int i = 0; i < N; i++) {
        CuckooInsert(&cuckooHt, i, "value" + to_string(i));
    }
    end = chrono::high_resolution_clock::now();
    auto cuckoo_time = chrono::duration_cast<chrono::microseconds>(end - start).count();
    cout << "cuckoo (insert " << N << " elements): " << cuckoo_time << " mcs" << endl;
    cout << "number of evictions: " << cuckooHt.kicks << endl;
    CuckooClear(&cuckooHt);
}

int main() {
    testChainHash();
    testCuckooHash();
    performanceTest();
    
    cout << "\n\t fold method test" << endl;
    cout << "foldFunc(523456795, 1000) = " << foldFunc(523456795, 1000) << endl;
    cout << "expected: 523 + 456 + 795 = 1774, worked: 1774 % size = 774" << endl;
    
    return 0;
}