#include <iostream>
#include <string>
#include <vector>
#include "../2LR/db/array.h"
#include "../2LR/db/stack.h"
using namespace std;

struct ArrayClear {
    Array* arr;
    explicit ArrayClear (Array* a) : arr(a) {}
    ~ArrayClear() { Mclear(arr); }
};

struct StackClear {
    Stack* stack;
    explicit StackClear(Stack* st) : stack(st) {}
    ~StackClear() { Sclear(stack); }
};

string encode(int size, char route) {
    return to_string(size) + route;
}

static bool decode(const string& s, int& size, char& route) {
    if (s.size() < 2) return false;
    route = s.back();
    if (route != 'L' && route != 'R') return false;
    string num = s.substr(0, s.size() - 1);
    for (char c : num){
        if (c < '0' || c > '9') return false;}
    size = stoi(num);
    return size > 0;
}

static string strClean (const string& str) {
    string res;
    for (char c : str) {
        if (c != ' ' && c != '\'' && c != '"') res += c;
    }
    return res;
}

static bool parseInput(const string& line, Array* out, string& err) {
    size_t i = 0;
    size_t n = line.size();

    while (i < n && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n')) {
        i++;
    }

    if(i >= n || line[i] != '[') {
        err = "ожидался символ '['.";
        return false;}

    i++;

    while (i < n && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n')) {
        i++;
    }

    if (i < n && line[i] == ']') {
        i++;
        while (i < n && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n')) {
            i++;
        }
        if (i != n) {
            err = "лишние символы после ']'";
            return false;
        }
        return true;
    }

    while (true) {
        while (i < n && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n')) {
            i++;
        }
        if(i >= n || line[i] != '(') {
            err = "ожидался символ '('.";
            return false;}
        size_t close_pos = line.find(')', i);
        if (close_pos == string::npos) {
            err = "нет закрывающей ')'";
            return false;
        }
        string inner = line.substr(i+1, close_pos-(i+1));
        size_t comma = inner.find(',');

        if (comma == string::npos) {
            err = "нет запятой между значением размера и направления.";
            return false;
        }
        string strSize = strClean(inner.substr(0, comma));
        string strRoute = strClean(inner.substr(comma + 1));

        if (strSize.empty()){
            err = "параметр размера пуст.";
            return 0;
        }

        for (char c : strSize) {
            if (c < '0' || c > '9') {
                err = "размер должен состоять только из цифр.";
                return false;
            }
        }
        int size = stoi(strSize);

        if (size <= 0) {
            err = "размер астероида должен быть больше 0.";
            return false;}
        if (strRoute.size() != 1) {
            err = "неправильное значение направления. должно быть 'L' или 'R'.";
            return false;}
        char route = strRoute[0];
        if (route == 'l') route = 'L';
        if (route == 'r') route = 'R';

        if (route != 'L' && route != 'R') {
            err = "онеправильное значение для направления должно быть 'L' или 'R'.";
            return false;}

        Mpush_back(out, encode(size, route));

        i = close_pos + 1;
        while (i < n && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n')){
            i++;
        }
        if (i < n && line[i] == ',') {
            i++;
            continue;
        }
        if (i < n && line[i] == ']') {
            i++;
            while (i < n && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n')){
                i++;
            }
            if (i != n) {
                err = "лишние символы после ']'.";
                return false;
            }
        return true;
        }
        err = "после ')' ожидалась ',' или ']'.";
        return false;
    }


}


static bool simulate (Array* arr, Stack* st) {
    for (int i = 0; i < Msize(arr); i++){
        string s;
        if (!MgetAt(arr, i, s)) return false;

        int currSize;
        char currRoute;
        if(!decode(s, currSize, currRoute)) return false;

        if (currRoute == 'R') {
            Spush(st, s);
            continue;
        }
        bool alive = true;
        while (alive && !Sempty(st)) {
            string headStr = Spop(st);

            int headSize;
            char headRt;
            if (!decode(headStr, headSize, headRt)) return false;
            
            if (headRt == 'L') {
                Spush(st, headStr);
                break;
            }
            if (headSize > currSize) {
                Spush(st, encode(headSize-currSize, 'R'));
                alive = false;}
            else if (headSize == currSize) {
                alive = false;}
            else {
                currSize -= headSize;}
        }
        if (alive) Spush(st, encode(currSize, 'L'));
    }
    return true;
}

static bool printResult(Stack* st) {
    Stack reverse;
    Sinit(&reverse);
    StackClear clear(&reverse);

    while(!Sempty(st)) Spush(&reverse, Spop(st));

    cout << "[";
    bool first = true;
    while (!Sempty(&reverse)) {
        string s = Spop(&reverse);
        int size;
        char route;
        if (!decode(s, size, route)) return false;
        if (!first) cout << ", ";
        first = false;
        cout << "(" << size << ", " << route << ")";
    }
    cout << "]" << endl;
    return true;
}

int main() {
    cout << "Ввод: ";
    string line;
    if (!getline(cin, line)) {
        cerr << "ошибка: ввод пуст." << endl;
        return 1;
    }

    Array input;
    Minit(&input);
    ArrayClear inclear(&input);

    Stack result;
    Sinit(&result);
    StackClear resclear(&result);

    try {
        string err;
        if (!parseInput(line, &input, err)) {
            cerr << "ошибка ввода: " << err << endl;
            return 1;
        }
        if (!simulate(&input, &result)) {
            cerr << "ошибка при работе с СД." << endl;
            return 2;
        }
        if (!printResult(&result)) {
            cerr << "ошбка при выводе результата.";
            return 2;
        }
    } catch (const out_of_range& e) {
        cerr << "ошибкa: " << e.what() << endl;
        return 2;
    }
    return 0;
}

/*
g++ asteroids.cpp ../2LR/db/array.cpp ../2LR/db/stack.cpp -o asteroids

/*
[('30', 'R'), ('10', 'L'), ('25','L'), ('15','R'), ('10','L'), ('5','L')]
*/