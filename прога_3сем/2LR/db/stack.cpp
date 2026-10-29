#include<iostream>
#include <vector>
#include <stdexcept>
#include "stack.h"
using namespace std;

void Sinit(Stack* stack){
    stack->head = nullptr;
}

bool Sempty(Stack* stack){
    return stack->head == nullptr;
}

void Spush(Stack* stack, const string& str){
    SNode* new_SNode = new SNode{str, nullptr};
    new_SNode->next = stack->head;
    stack->head = new_SNode;

}

string Spop(Stack* stack) {
    if (Sempty(stack)) {
        throw std::out_of_range("Невозможно извлечь элемент: стек пуст");
    }
    SNode* old_head = stack->head;
    std::string data = old_head->data;
    
    stack->head = old_head->next;
    delete old_head;
    
    return data;
}

vector<string> Sget(Stack* stack){
    vector<string> result;
    SNode* curr = stack->head;
    while (curr != nullptr){
        result.push_back(curr->data);
        curr = curr->next;
    }
    return result;
} 

void Sclear(Stack* stack){
    while (stack->head != nullptr){
        SNode* popped = stack->head;
        stack->head = stack->head->next;
        delete popped;
    }
}