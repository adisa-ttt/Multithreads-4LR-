#include <iostream>
#include <string>
#include <stdexcept>
#include <new>
#include "../2LR/db/array.h"
using namespace std;

static const int MAX_N = 100000;
static const int MAX_VALUE = 1000000000;

struct ArrayClear {
    Array* arr;
    explicit ArrayClear (Array* a) : arr(a) {}
    ~ArrayClear() { Mclear(arr); }
};

static string pad10(int value) {
    string s = to_string(value);
    while (s.size() < 10) s = "0" + s;
    return s;
}

static string encode(int width, int height) {
    return pad10(width) + pad10(height);
}

static bool decode(const string& s, int& width, int& height) {
    if (s.size() != 20) return false;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
    }
    width = stoi(s.substr(0, 10));
    height = stoi(s.substr(10, 10));
    return width > 0 && height > 0;
}

static bool parseNumber(const string& str, int maxValue, int& value, string& err, const string& what) {
    for (char c : str) {
        if (c < '0' || c > '9') {
            err = "'" + str + "' (" + what + ") не является натуральным числом.";
            return false;}
    }
    try {
        value = stoi(str);
    } catch (const out_of_range&) {
        err = "значение '" + str + "' (" + what + ") слишком велико.";
        return false;
    }
    if (value < 1 || value > maxValue) {
        err = "значение " + str + " (" + what + ") вне диапазона, допустимо от 1 до " + to_string(maxValue) + ".";
        return false;}
    return true;
}

static bool merge(Array* arr, int lo, int mid, int hi) {
    Array tmp;
    Minit(&tmp);
    ArrayClear tmpclear(&tmp);

    int i = lo;
    int j = mid + 1;
    string a;
    string b;
    while (i <= mid && j <= hi) {
        if (!MgetAt(arr, i, a) || !MgetAt(arr, j, b)) return false;
        if (a <= b) {
            Mpush_back(&tmp, a);
            i++;
        } else {
            Mpush_back(&tmp, b);
            j++;
        }
    }
    while (i <= mid) {
        if (!MgetAt(arr, i, a)) return false;
        Mpush_back(&tmp, a);
        i++;
    }
    while (j <= hi) {
        if (!MgetAt(arr, j, b)) return false;
        Mpush_back(&tmp, b);
        j++;
    }
    for (int k = 0; k < Msize(&tmp); k++) {
        string s;
        if (!MgetAt(&tmp, k, s) || !Mset(arr, lo + k, s)) return false;
    }
    return true;
}

static bool mergeSort(Array* arr, int lo, int hi) {
    if (lo >= hi) return true;
    int mid = lo + (hi - lo) / 2;
    if (!mergeSort(arr, lo, mid)) return false;
    if (!mergeSort(arr, mid + 1, hi)) return false;
    return merge(arr, lo, mid, hi);
}

static bool calcHeight(Array* arr, long long& sum) {
    int n = Msize(arr);
    for (int i = 0; i < n; i++) {
        string s;
        if (!MgetAt(arr, i, s)) return false;
        int currW;
        int currH;
        if (!decode(s, currW, currH)) return false;

        if (i + 1 < n) {
            string next;
            if (!MgetAt(arr, i + 1, next)) return false;
            int nextW;
            int nextH;
            if (!decode(next, nextW, nextH)) return false;
            if (nextW == currW) continue;
        }
        sum += currH;
    }
    return true;
}

int main() {
    cout << "Ввод: ";
    string token;
    string err;
    if (!(cin >> token)) {
        cerr << "ошибка: ввод пуст." << endl;
        return 1;
    }

    int n;
    if (!parseNumber(token, MAX_N, n, err, "количество блоков")) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }

    Array blocks;
    Minit(&blocks);
    ArrayClear blocksclear(&blocks);

    try {
        for (int i = 0; i < n; i++) {
            string strW;
            string strH;
            if (!(cin >> strW >> strH)) {
                cerr << "ошибка ввода: ожидалось " << n << " пар чисел, получено " << i << "." << endl;
                return 1;
            }
            int width;
            int height;
            if (!parseNumber(strW, MAX_VALUE, width, err, "ширина")) {
                cerr << "ошибка ввода (блок " << i + 1 << "): " << err << endl;
                return 1;
            }
            if (!parseNumber(strH, MAX_VALUE, height, err, "высота")) {
                cerr << "ошибка ввода (блок " << i + 1 << "): " << err << endl;
                return 1;
            }
            Mpush_back(&blocks, encode(width, height));
        }

        string extra;
        if (cin >> extra) {
            cerr << "ошибка ввода: лишние данные после последнего блока." << endl;
            return 1;
        }

        if (!mergeSort(&blocks, 0, Msize(&blocks) - 1)) {
            cerr << "ошибка при работе с СД." << endl;
            return 2;
        }

        long long sum = 0;
        if (!calcHeight(&blocks, sum)) {
            cerr << "ошибка при подсчете высоты." << endl;
            return 2;
        }
        cout << "Вывод: " << sum << endl;
    } catch (const bad_alloc&) {
        cerr << "ошибка: не хватает памяти." << endl;
        return 3;
    } catch (const out_of_range& e) {
        cerr << "ошибка: " << e.what() << endl;
        return 2;
    }
    return 0;
}

/*
g++ pyramid.cpp ../2LR/db/array.cpp -o pyramid

3
3 1
2 2
3 3
*/