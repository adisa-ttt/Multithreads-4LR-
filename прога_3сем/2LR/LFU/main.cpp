#include <iostream>
#include <string>
#include <sstream>
#include <stdexcept>
#include <new>
#include "/home/adiss/прога_3сем/2LR/db/array.h"
#include "LFUcashe.h"
using namespace std;

static const int MAX_Q = 2000000;

struct ArrayClear {
    Array* arr;
    explicit ArrayClear (Array* a) : arr(a) {}
    ~ArrayClear() { Mclear(arr); }
};

struct CacheClear {
    LFUCash* cache;
    explicit CacheClear(LFUCash* c) : cache(c) {}
    ~CacheClear() { lfuClear(cache); }
};

static bool parseInt(const string& str, int& value) {
    if (str.empty()) return false;
    size_t start = (str[0] == '-') ? 1 : 0;
    if (start == str.size()) return false;
    for (size_t i = start; i < str.size(); i++) {
        if (str[i] < '0' || str[i] > '9') return false;}
    try {
        value = stoi(str);
    } catch (const out_of_range&) {
        return false;
    }
    return true;
}

// Первая строка: "cap = 3, Q = 10" (подойдет и "3 10"): в ней должно быть ровно два неотрицательных числа
static bool parseHeader(const string& line, int& cap, int& q, string& err) {
    int numbers[2];
    int count = 0;
    size_t i = 0;
    while (i < line.size()) {
        char c = line[i];
        if (c == '-' && i + 1 < line.size() && line[i + 1] >= '0' && line[i + 1] <= '9') {
            err = "числа в первой строке не могут быть отрицательными.";
            return false;
        }
        if (c >= '0' && c <= '9') {
            size_t start = i;
            while (i < line.size() && line[i] >= '0' && line[i] <= '9') i++;
            if (count == 2) {
                err = "в первой строке должно быть два числа: емкость и количество запросов.";
                return false;
            }
            if (!parseInt(line.substr(start, i - start), numbers[count])) {
                err = "число '" + line.substr(start, i - start) + "' слишком большое.";
                return false;
            }
            count++;
        } else {
            i++;
        }
    }
    if (count != 2) {
        err = "в первой строке должно быть два числа: емкость и количество запросов.";
        return false;
    }
    cap = numbers[0];
    q = numbers[1];
    return true;
}

static string toUpper(string s) {
    for (char& c : s) {
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');}
    return s;
}

// Разбирает запросы вида "SET 5 7 GET 1 ..." и кладет их в Array строками "S 5 7" и "G 1"
static bool parseQueries(const string& text, Array* out, string& err) {
    string cleaned = text;
    for (char& c : cleaned) {
        if (c == ',' || c == ';' || c == '=' || c == '[' || c == ']' || c == '\r') c = ' ';}

    istringstream iss(cleaned);
    string token;
    bool first = true;
    int number = 0;
    while (iss >> token) {
        string cmd = toUpper(token);
        if (first && cmd == "QUERIES") { first = false; continue;}
        first = false;

        if (cmd == "SET") {
            string a;
            string b;
            int key;
            int value;
            if (!(iss >> a >> b) || !parseInt(a, key) || !parseInt(b, value)) {
                err = "запрос " + to_string(number + 1) + ": после SET должны идти два целых числа.";
                return false;
            }
            Mpush_back(out, "S " + to_string(key) + " " + to_string(value));
        } else if (cmd == "GET") {
            string a;
            int key;
            if (!(iss >> a) || !parseInt(a, key)) {
                err = "запрос " + to_string(number + 1) + ": после GET должно идти целое число.";
                return false;
            }
            Mpush_back(out, "G " + to_string(key));
        } else {
            err = "запрос " + to_string(number + 1) + ": неизвестная команда '" + token + "' (ожидалось SET или GET).";
            return false;
        }
        number++;
    }
    return true;
}

// Выполняет запросы по порядку. Результаты GET дописываются в result.
// false = внутренняя ошибка (испорченный запрос в массиве)
static bool run(Array* queries, LFUCash* cache, string& result) {
    bool firstOut = true;
    for (int i = 0; i < Msize(queries); i++) {
        string s;
        if (!MgetAt(queries, i, s)) return false;
        istringstream iss(s);
        string type;
        int key;
        iss >> type >> key;
        if (type == "S") {
            int value;
            if (!(iss >> value)) return false;
            lfuSet(cache, key, value);
        } else if (type == "G") {
            int value;
            string out = lfuGet(cache, key, value) ? to_string(value) : "-1";
            if (!firstOut) result += ' ';
            firstOut = false;
            result += out;
        } else {
            return false;
        }
    }
    return true;
}

int main() {
    cout << "Ввод: ";
    string line;
    if (!getline(cin, line)) {
        cerr << "ошибка: ввод пуст." << endl;
        return 1;
    }

    string err;
    int cap;
    int q;
    if (!parseHeader(line, cap, q, err)) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }
    if (q > MAX_Q) {
        cerr << "ошибка ввода: запросов больше " << MAX_Q << "." << endl;
        return 1;
    }

    // запросы могут занимать несколько строк
    string text;
    string next;
    while (getline(cin, next)) {
        text += next;
        text += ' ';
    }

    Array queries;
    Minit(&queries);
    ArrayClear qclear(&queries);

    LFUCash cache;
    try {
        if (!lfuInit(&cache, cap)) {
            cerr << "ошибка ввода: емкость должна быть от 0 до 1000000." << endl;
            return 1;
        }
        CacheClear cclear(&cache);

        if (!parseQueries(text, &queries, err)) {
            cerr << "ошибка ввода: " << err << endl;
            return 1;
        }
        if (Msize(&queries) != q) {
            cerr << "ошибка ввода: указано Q = " << q << ", а запросов " << Msize(&queries) << "." << endl;
            return 1;
        }

        string result;
        if (!run(&queries, &cache, result)) {
            cerr << "ошибка при работе с СД." << endl;
            return 2;
        }
        cout << result << endl;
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
g++ main.cpp LFUcashe.cpp /home/adiss/прога_3сем/2LR/db/array.cpp /home/adiss/прога_3сем/2LR/db/double_list.cpp /home/adiss/прога_3сем/2LR/HashTable/ChainHash.cpp -o lfu

cap = 3, Q = 10
Queries = SET 5 7 SET 4 6 SET 3 5 SET 2 4 SET 1 3 GET 1 GET 2 GET 3 GET 4 GET 5

cap = 2, Q = 7
Queries = SET 1 10 SET 2 20 GET 1 GET 1 GET 2 SET 3 30 GET 2
*/
