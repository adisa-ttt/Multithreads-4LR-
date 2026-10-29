#include <iostream>
#include <string>
#include <stdexcept>
#include <new>
#include "../2LR/db/array.h"
#include "../2LR/db/stack.h"
#include "../2LR/db/queue.h"
using namespace std;

static const int MAX_TABLE = 1114112;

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

struct QueueClear {
    Queue* que;
    explicit QueueClear(Queue* q) : que(q) {}
    ~QueueClear() { Qclear(que); }
};

struct HNode {
    int weight;
    int left;
    int right;
    string symbol;
};

static string packNode(const HNode& node) {
    return to_string(node.weight) + " " + to_string(node.left) 
    + " " + to_string(node.right) + " " + node.symbol;
}

static bool unpackNode(const string& s, HNode& node) {
    size_t p1 = s.find(' ');
    if (p1 == string::npos) return false;
    size_t p2 = s.find(' ', p1 + 1);
    if (p2 == string::npos) return false;
    size_t p3 = s.find(' ', p2 + 1);
    if (p3 == string::npos) return false;
    node.weight = stoi(s.substr(0, p1));
    node.left = stoi(s.substr(p1 + 1, p2 - p1 - 1));
    node.right = stoi(s.substr(p2 + 1, p3 - p2 - 1));
    node.symbol = s.substr(p3 + 1);
    return true;
}

static bool getNode(Array* pool, int id, HNode& node) {
    string s;
    if (!MgetAt(pool, id, s)) return false;
    return unpackNode(s, node);
}

static bool putNode(Array* pool, int id, const HNode& node) {
    return Mset(pool, id, packNode(node));
}

static int addNode(Array* pool, const HNode& node) {
    Mpush_back(pool, packNode(node));
    return Msize(pool) - 1;
}

static string pad10(int value) {
    string s = to_string(value);
    while (s.size() < 10) s = "0" + s;
    return s;
}

static string trim(const string& str) {
    size_t start = 0;
    size_t end = str.size();
    while (start < end && (str[start] == ' ' || str[start] == '\t' || str[start] == '\r')) start++;
    while (end > start && (str[end - 1] == ' ' || str[end - 1] == '\t' || str[end - 1] == '\r')) end--;
    return str.substr(start, end - start);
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

static int symbolLen(const string& s, size_t pos) {
    unsigned char c = (unsigned char)s[pos];
    int len = 0;
    if (c < 0x80) len = 1;
    else if (c >= 0xC2 && c <= 0xDF) len = 2;
    else if (c >= 0xE0 && c <= 0xEF) len = 3;
    else if (c >= 0xF0 && c <= 0xF4) len = 4;
    if (len == 0 || pos + len > s.size()) return 0;
    for (int i = 1; i < len; i++) {
        unsigned char t = (unsigned char)s[pos + i];
        if ((t & 0xC0) != 0x80) return 0;
    }
    return len;
}

static bool splitSymbols(const string& text, Array* out, string& err) {
    size_t i = 0;
    while (i < text.size()) {
        int len = symbolLen(text, i);
        if (len == 0) {
            err = "строка содержит неверный UTF-8 символ (байт " + to_string(i + 1) + ").";
            return false;
        }
        Mpush_back(out, text.substr(i, len));
        i += len;
    }
    return true;
}

static bool buildLeaves(Array* symbols, Array* distinct, Array* pool) {
    int n = Msize(symbols);
    Array sorted;
    Minit(&sorted);
    ArrayClear sortedclear(&sorted);
    for (int i = 0; i < n; i++) {
        string s;
        if (!MgetAt(symbols, i, s)) return false;
        Mpush_back(&sorted, s);
    }
    if (!mergeSort(&sorted, 0, n - 1)) return false;

    int i = 0;
    while (i < n) {
        string s;
        if (!MgetAt(&sorted, i, s)) return false;
        int j = i;
        while (j < n) {
            string t;
            if (!MgetAt(&sorted, j, t)) return false;
            if (t != s) break;
            j++;
        }
        Mpush_back(distinct, s);
        addNode(pool, HNode{j - i, -1, -1, s});
        i = j;
    }
    return true;
}

static bool makeOrder(Array* pool, int k, Array* order) {
    for (int id = 0; id < k; id++) {
        HNode node;
        if (!getNode(pool, id, node)) return false;
        Mpush_back(order, pad10(node.weight) + pad10(id));
    }
    return mergeSort(order, 0, k - 1);
}

static bool frontOf(Queue* que, string& out) {
    if (Qempty(que)) return false;
    out = que->head->person;
    return true;
}

static bool takeSmallest(Array* pool, Queue* q1, Queue* q2, int& id) {
    string s1;
    string s2;
    bool has1 = frontOf(q1, s1);
    bool has2 = frontOf(q2, s2);
    Queue* from = nullptr;
    if (has1 && has2) {
        HNode a;
        HNode b;
        if (!getNode(pool, stoi(s1), a) || !getNode(pool, stoi(s2), b)) return false;
        from = (a.weight <= b.weight) ? q1 : q2;
    } else if (has1) {
        from = q1;
    } else if (has2) {
        from = q2;
    } else {
        return false;
    }
    id = stoi(Qpop(from));
    return true;
}

static bool buildTree(Array* pool, Array* order, int k, int& root) {
    if (k == 1) {
        root = 0;
        return true;
    }

    Queue q1;
    Qinit(&q1);
    QueueClear q1clear(&q1);
    Queue q2;
    Qinit(&q2);
    QueueClear q2clear(&q2);

    for (int i = 0; i < k; i++) {
        string s;
        if (!MgetAt(order, i, s)) return false;
        Qpush(&q1, to_string(stoi(s.substr(10))));
    }

    for (int step = 0; step < k - 1; step++) {
        int left;
        int right;
        if (!takeSmallest(pool, &q1, &q2, left)) return false;
        if (!takeSmallest(pool, &q1, &q2, right)) return false;
        HNode a;
        HNode b;
        if (!getNode(pool, left, a) || !getNode(pool, right, b)) return false;
        int parent = addNode(pool, HNode{a.weight + b.weight, left, right, ""});
        Qpush(&q2, to_string(parent));
    }
    root = Msize(pool) - 1;
    return true;
}

static bool buildCodes(Array* pool, int root, Array* codes) {
    Stack st;
    Sinit(&st);
    StackClear stclear(&st);
    Spush(&st, to_string(root) + " ");

    while (!Sempty(&st)) {
        string s = Spop(&st);
        size_t space = s.find(' ');
        if (space == string::npos) return false;
        int id = stoi(s.substr(0, space));
        string code = s.substr(space + 1);

        HNode node;
        if (!getNode(pool, id, node)) return false;
        if (!node.symbol.empty()) {
            if (code.empty()) code = "0";
            if (!Mset(codes, id, code)) return false;
        } else {
            Spush(&st, to_string(node.right) + " " + code + "1");
            Spush(&st, to_string(node.left) + " " + code + "0");
        }
    }
    return true;
}

// -------------------------------------- кодирование ----------

static int findSymbol(Array* distinct, const string& symbol) {
    int lo = 0;
    int hi = Msize(distinct) - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        string cur;
        if (!MgetAt(distinct, mid, cur)) return -1;
        if (cur == symbol) return mid;
        if (cur < symbol) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

static bool encodeSymbols(Array* symbols, Array* distinct, Array* codes, string& bits) {
    for (int i = 0; i < Msize(symbols); i++) {
        string s;
        if (!MgetAt(symbols, i, s)) return false;
        int id = findSymbol(distinct, s);
        if (id < 0) return false;
        string code;
        if (!MgetAt(codes, id, code)) return false;
        bits += code;
    }
    return true;
}

static bool printTable(Array* order, Array* distinct, Array* codes) {
    for (int i = Msize(order) - 1; i >= 0; i--) {
        string s;
        if (!MgetAt(order, i, s)) return false;
        int id = stoi(s.substr(10));
        string symbol;
        string code;
        if (!MgetAt(distinct, id, symbol) || !MgetAt(codes, id, code)) return false;
        cout << symbol << " " << code << endl;
    }
    return true;
}

// ----------------------------------- декдирование ----------

static bool buildTrie(Array* symbols, Array* codes, Array* trie, string& err) {
    addNode(trie, HNode{0, -1, -1, ""});

    for (int i = 0; i < Msize(symbols); i++) {
        string symbol;
        string code;
        if (!MgetAt(symbols, i, symbol) || !MgetAt(codes, i, code)) {
            err = "внутренняя ошибка таблицы.";
            return false;
        }
        if (code.empty()) {
            err = "код символа '" + symbol + "' пуст.";
            return false;
        }

        int cur = 0;
        for (char ch : code) {
            HNode node;
            if (!getNode(trie, cur, node)) { err = "внутренняя ошибка дерева."; return false; }
            if (!node.symbol.empty()) {
                err = "код символа '" + symbol + "' начинается с кода другого символа.";
                return false;
            }
            int next = (ch == '0') ? node.left : node.right;
            if (next == -1) {
                next = addNode(trie, HNode{0, -1, -1, ""});
                if (ch == '0') node.left = next;
                else node.right = next;
                if (!putNode(trie, cur, node)) { err = "внутренняя ошибка дерева."; return false; }
            }
            cur = next;
        }

        HNode last;
        if (!getNode(trie, cur, last)) { err = "внутренняя ошибка дерева."; return false; }
        if (!last.symbol.empty()) {
            err = "код символа '" + symbol + "' уже занят другим символом.";
            return false;
        }
        if (last.left != -1 || last.right != -1) {
            err = "код символа '" + symbol + "' является началом кода другого символа.";
            return false;
        }
        last.symbol = symbol;
        if (!putNode(trie, cur, last)) { err = "внутренняя ошибка дерева."; return false; }
    }
    return true;
}

static bool decodeBits(Array* trie, const string& bits, string& result, string& err) {
    int cur = 0;
    for (size_t i = 0; i < bits.size(); i++) {
        char ch = bits[i];
        if (ch != '0' && ch != '1') {
            err = " допустимы только 0 и 1.";
            return false;
        }
        HNode node;
        if (!getNode(trie, cur, node)) { err = "внутренняя ошибка дерева."; return false; }
        int next = (ch == '0') ? node.left : node.right;
        if (next == -1) {
            err = "код не соответствует таблице (позиция " + to_string(i + 1) + ").";
            return false;
        }
        HNode nextNode;
        if (!getNode(trie, next, nextNode)) { err = "внутренняя ошибка дерева."; return false; }
        if (!nextNode.symbol.empty()) {
            result += nextNode.symbol;
            cur = 0;
        } else {
            cur = next;
        }
    }
    if (cur != 0) {
        err = "код оборван: последние биты не образуют код символа.";
        return false;
    }
    return true;
}

static bool parseCount(const string& str, int& value, string& err) {
    if (str.empty()) {
        err = "количество символов не указано.";
        return false;}
    for (char c : str) {
        if (c < '0' || c > '9') {
            err = "'" + str + "' не является натуральным числом.";
            return false;}
    }
    try {
        value = stoi(str);
    } catch (const out_of_range&) {
        err = "число '" + str + "' слишком большое.";
        return false;
    }
    if (value < 1 || value > MAX_TABLE) {
        err = "количество символов должно быть от 1 до " + to_string(MAX_TABLE) + ".";
        return false;}
    return true;
}

static bool readTable(int k, Array* symbols, Array* codes, string& err) {
    for (int i = 0; i < k; i++) {
        string line;
        if (!getline(cin, line)) {
            err = "ожидалось строк таблицы: " + to_string(k) + ", получено: " + to_string(i) + ".";
            return false;
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        string num = to_string(i + 1);
        if (line.empty()) {
            err = "строка таблицы " + num + " пуста.";
            return false;
        }
        int len = symbolLen(line, 0);
        if (len == 0) {
            err = "строка таблицы " + num + ": неверный UTF-8 символ.";
            return false;
        }
        if (line.size() < (size_t)len + 2 || line[len] != ' ') {
            err = "строка таблицы " + num + " должна иметь вид: <символ> <код>.";
            return false;
        }
        string code = line.substr(len + 1);
        for (char c : code) {
            if (c != '0' && c != '1') {
                err = "строка таблицы " + num + ": код должен состоять только из 0 и 1.";
                return false;
            }
        }
        Mpush_back(symbols, line.substr(0, len));
        Mpush_back(codes, code);
    }
    return true;
}

static bool checkDistinct(Array* symbols, string& err) {
    int n = Msize(symbols);
    Array sorted;
    Minit(&sorted);
    ArrayClear sortedclear(&sorted);
    for (int i = 0; i < n; i++) {
        string s;
        if (!MgetAt(symbols, i, s)) { err = "внутренняя ошибка таблицы."; return false; }
        Mpush_back(&sorted, s);
    }
    if (!mergeSort(&sorted, 0, n - 1)) { err = "внутренняя ошибка таблицы."; return false; }
    for (int i = 0; i + 1 < n; i++) {
        string a;
        string b;
        if (!MgetAt(&sorted, i, a) || !MgetAt(&sorted, i + 1, b)) {
            err = "внутренняя ошибка таблицы.";
            return false;
        }
        if (a == b) {
            err = "символ '" + a + "' встречается в таблице дважды.";
            return false;
        }
    }
    return true;
}

static int encodeMode() {
    cout << "Строка: ";
    string text;
    if (!getline(cin, text)) {
        cerr << "ошибка: ввод пуст." << endl;
        return 1;
    }
    if (!text.empty() && text.back() == '\r') text.pop_back();
    if (text.empty()) {
        cerr << "ошибка ввода: строка пуста." << endl;
        return 1;
    }

    string err;
    Array symbols;
    Minit(&symbols);
    ArrayClear symclear(&symbols);
    if (!splitSymbols(text, &symbols, err)) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }

    Array distinct;
    Minit(&distinct);
    ArrayClear distclear(&distinct);
    Array pool;
    Minit(&pool);
    ArrayClear poolclear(&pool);
    Array order;
    Minit(&order);
    ArrayClear orderclear(&order);
    Array codes;
    Minit(&codes);
    ArrayClear codesclear(&codes);

    if (!buildLeaves(&symbols, &distinct, &pool)) {
        cerr << "ошибка при работе с СД." << endl;
        return 2;
    }
    int k = Msize(&distinct);
    int root = 0;
    if (!makeOrder(&pool, k, &order) || !buildTree(&pool, &order, k, root)) {
        cerr << "ошибка при построении дерева." << endl;
        return 2;
    }
    for (int i = 0; i < k; i++) Mpush_back(&codes, "");
    if (!buildCodes(&pool, root, &codes)) {
        cerr << "ошибка при построении кодов." << endl;
        return 2;
    }

    string bits;
    if (!encodeSymbols(&symbols, &distinct, &codes, bits)) {
        cerr << "ошибка при кодировании." << endl;
        return 2;
    }

    cout << "Количество символов в таблице: " << k << endl;
    cout << "Таблица:" << endl;
    if (!printTable(&order, &distinct, &codes)) {
        cerr << "ошибка при выводе таблицы." << endl;
        return 2;
    }
    cout << "Код: " << bits << endl;

    // проверка: раскодируем и сравниваем с исходной строкой
    Array trie;
    Minit(&trie);
    ArrayClear trieclear(&trie);
    string restored;
    if (!buildTrie(&distinct, &codes, &trie, err) || !decodeBits(&trie, bits, restored, err) || restored != text) {
        cerr << "ошибка: проверка раскодирования не пройдена." << endl;
        return 2;
    }
    cout << "Проверка: строка восстановлена верно." << endl;
    return 0;
}

static int decodeMode() {
    cout << "Количество символов в таблице: ";
    string line;
    if (!getline(cin, line)) {
        cerr << "ошибка: ввод пуст." << endl;
        return 1;
    }
    string err;
    int k;
    if (!parseCount(trim(line), k, err)) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }

    cout << "Таблица (по строке на символ: символ, пробел, код):" << endl;
    Array symbols;
    Minit(&symbols);
    ArrayClear symclear(&symbols);
    Array codes;
    Minit(&codes);
    ArrayClear codesclear(&codes);
    if (!readTable(k, &symbols, &codes, err)) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }
    if (!checkDistinct(&symbols, err)) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }

    cout << "Код: ";
    string bits;
    if (!getline(cin, bits)) {
        cerr << "ошибка: код не введен." << endl;
        return 1;
    }
    bits = trim(bits);
    if (bits.empty()) {
        cerr << "ошибка ввода: код пуст." << endl;
        return 1;
    }

    Array trie;
    Minit(&trie);
    ArrayClear trieclear(&trie);
    if (!buildTrie(&symbols, &codes, &trie, err)) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }
    string result;
    if (!decodeBits(&trie, bits, result, err)) {
        cerr << "ошибка ввода: " << err << endl;
        return 1;
    }
    cout << "Строка: " << result << endl;
    return 0;
}

int main() {
    cout << "1 - закодировать строку, 2 - раскодировать код" << endl;
    cout << "Режим: ";
    string mode;
    if (!getline(cin, mode)) {
        cerr << "ошибка: ввод пуст." << endl;
        return 1;
    }
    mode = trim(mode);

    try {
        if (mode == "1") return encodeMode();
        if (mode == "2") return decodeMode();
        cerr << "ошибка ввода: режим должен быть 1 или 2." << endl;
        return 1;
    } catch (const bad_alloc&) {
        cerr << "ошибка: не хватает памяти." << endl;
        return 3;
    } catch (const exception& e) {
        cerr << "ошибка: " << e.what() << endl;
        return 2;
    }
}

/*
g++ huffman.cpp ../2LR/db/array.cpp ../2LR/db/stack.cpp ../2LR/db/queue.cpp -o huffman

1
abracadabra

2
5
a 0
b 11
r 101
c 1000
d 1001
01110101000010010111010
*/