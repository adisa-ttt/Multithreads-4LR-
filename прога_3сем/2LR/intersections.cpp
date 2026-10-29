#include "../2LR/set/hashSet.h"
#include "../2LR/db/array.h"
#include <iostream>
#include <sstream>
#include <vector>
#include <algorithm>

using namespace std;

struct ArrayClear {
    Array* arr;
    explicit ArrayClear (Array* a) : arr(a) {}
    ~ArrayClear() {Mclear(arr);}
};

struct SetClear {
    HashSet* set;
    int count;
    SetClear() : set(nullptr), count(0) {}
    ~SetClear() {
        for (int i = 0; i < count; i++) Hclear(&set[i]);
        delete[] set;
    }
};

static string strClean (const string& str) {
    string res;
    for (char c : str) {
        if (c != ' ' && c != '\'' && c != '"') res += c;
    }
    return res;
}

static bool parseNums(const string& str, int& value, string& err) {
    if (str.empty()){
        err = " элемент множества пропущен.";
        return 0;}
    for (char c : str) {
        if (c < '0' || c > '9') {
            err = " множество должно состоять только из цифр.";
            return false;}
    }
    value = stoi(str);
    if (value <= 0){ 
        err = " элемент множества должен быть больше 0.";
        return false;}
    return true;
}

static bool parseInput(const string& line, Array* out, string& err) {
    size_t i = 0;
    size_t n = line.size();

    auto skip = [&]() {
        while (i < n && (line[i] == ' ' 
            || line[i] == '\t' || line[i] == '\n')) i++;
    };

    if (i >= n || line[i] != '{') {
        err = " ожидадс символ  '{'.";
        return false;}
    i++;

    skip();
    if (i < n && line[i] == '}') {
        skip();
        if (i != n) {
            err = " лишние символы после '}'.";
            return false;}
        return true;
    }

    while(true) {
        skip();
        if (i >= n || line[i] != '{') {
            err = " ожидался символ '{' перед подмножеством.";
            return false;}
        size_t close_pos = line.find('}', i);
        if (close_pos == string::npos) {
            err = " нет '}'";
            return false;}
        string inner = line.substr(i+1, close_pos-(i+1));
        string joined;

        if (!strClean(inner).empty()) {
            size_t start = 0;
            while(true) {
                size_t comma = inner.find(',', start);
                string strNum;
                if (comma == string::npos) {
                    strNum = strClean(inner.substr(start));}
                else {
                    strNum = strClean(inner.substr(start, comma-start));
                }

                int value;
                if (!parseNums(strNum, value, err)) return false;
                if (!joined.empty()) joined += ' ';
                joined += to_string(value);
                
                if (comma == string::npos) break;
                start = comma + 1;
            }
        }
        Mpush_back(out, joined);
        i = close_pos+1;
        skip();
        if (i < n && line[i] == ',') {
            i++;
            continue;}
        if (i < n && line[i] == '}') {
            i++;
            skip();
            if (i != n) {
                err = " лишние символы после '}'.";
                return false;}
            return true;
        }
        err = "после '}' ожидался ',' или '}'.";
        return false;
    }
}

static void createSet(HashSet* set, const string& str) {
    Hinit(set);
    istringstream iss(str);
    int value;
    while (iss >> value) Hadd(set, value);
}

static vector<int> commonEls(HashSet* a, HashSet* b) {
    HashSet* small = (Hsize(a) <= Hsize(b)) ? a : b;
    HashSet* big = (small == a) ? b : a;

    vector<int> result;
    vector<int> items = Hget(small);
    for (int x : items) {
        if (H_at(big, x)) result.push_back(x);
    }
    return result;
}

static string SetToStr(HashSet* set) {
    vector<int> items = Hget(set);
    sort(items.begin(), items.end());
    string res = "{";
    for (int i = 0; i < items.size(); i++) {
        if (i) res += ", ";
        res += to_string(items[i]);
    }
    return res + "}";
}

int main() {
    cout << "Ввод: ";
    string line;
    if (!getline(cin, line)) {
        cerr << "ошибка: ввод пуст.";
        return 1;}
    Array input;
    Minit(&input);
    ArrayClear inclear(&input);

    SetClear setclear;

    try {
        string err;
        if (!parseInput(line, &input, err)) {
            cerr << "ошибка ввода:" << err << endl;
            return 1;}
        int n = Msize(&input);
        if (n < 2) {
            cerr << "ошибка: нужно минимум 2 множества." << endl;
            return 1;}
        
        setclear.set = new HashSet[n]();
        setclear.count = n;

        for(int i = 0; i < n; i++) {
            string str;
            if (!MgetAt(&input, i, str)) {
                cerr << "ошибка при работе с СД." << endl;
                return 2;
            }
            createSet(&setclear.set[i], str);
        }

        int maxCommon = -1;
        int first = 1;
        int second = 1;

        for(int a = 0; a < n; a++) {
            for (int b = a+1; b < n; b++) {
                int common = (int)commonEls(&setclear.set[a]
                , &setclear.set[b]).size();
                if (common >= maxCommon) {
                    maxCommon = common;
                    first = a;
                    second = b;
                }
            }
        }
        cout << "Вывод: ";
        if (maxCommon == 0) {
            cout << "ни у одной пары множеств нет общих элементов." << endl;
            return 0;}
        vector<int> common = commonEls(&setclear.set[first], &setclear.set[second]);
        sort(common.begin(), common.end());
        cout << "{" << SetToStr(&setclear.set[first]) << ", " 
            << SetToStr(&setclear.set[second]) << "}, количество общих элементов: " << maxCommon
            << " (";
        cout << (common.size() == 1 ? "элемент " : "элементы "); 

        for(size_t k = 0; k < common.size(); k++) {
            if (k > 0) cout << (k + 1 == common.size() ? " и " : ", ");
            cout << common[k];
        }
        cout << ")" << endl;
    } catch (const bad_alloc&) {
        cerr << "ошибка: не хватает памяти.";
        return 3;
    } catch (const out_of_range& e) {
        cerr << "ошибка: " << e.what() << endl;
        return 2;
    }
    return 0;
}

/*
g++ intersections.cpp ../2LR/db/array.cpp ../2LR/set/hashSet.cpp -o intersections
./intersections

{{1, 2, 3}, {2, 3, 4}, {5, 6}, {3, 4, 5}}
{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}
{{1, 2, 3}, {1, 2, 4}, {1, 2, 5}}
{{1, 2, 3, 4, 5}, {3, 4, 5, 6, 7}, {5, 6, 7, 8}}
{{}, {1, 2}, {}}
*/