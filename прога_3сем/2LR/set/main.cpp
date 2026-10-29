#include <iostream>
#include <fstream>
#include <sstream>
#include "main.h"
#include <map>
#include <vector>
#include <string>
using namespace std;

map<string, Structure> registr;

vector<string> parseQuery (const string& query){
    vector<string> tokens;
    istringstream iss (query);
    string token;
    while (iss >> token){
        tokens.push_back(token);
    }
    return tokens;
}

static bool parseInt(const string& s, int& out) {
    try {
        size_t pos = 0;
        int v = stoi(s, &pos);
        if (pos != s.size()) return false;
        out = v;
        return true;
    } catch (const exception&) {
        return false;
    }
}

StructType typeFromCode(char code) {
    switch (code) {
        case 'H': return SET;
        default:  return SET;
    }
}

bool ctreateStruct(const string& name, char typeCode){
    if (typeCode == 'H'){
        HashSet* hs = new HashSet;
        Hinit(hs);
        registr[name] = {SET, hs};
    } else return false;
    return true;
}

bool executeCmd (const std::string& query){
    vector<string> tokens = parseQuery(query);
    if (tokens.empty()) return false;

    string cmd = tokens[0];
    if (tokens.size() < 2){
        cout << "error: missing structure name." << endl;
        return false;
    }
    string name = tokens[1];
    char typeCode = (cmd == "SETADD" || cmd == "SETDEL" || cmd == "SET_AT") ? 'H' : cmd[0];
    StructType expectedType = typeFromCode(typeCode);
    bool exists = (registr.find(name) != registr.end());

    if (!exists) {
        if (cmd == "SETADD"){
                if (!ctreateStruct(name, typeCode)){
                    cout << "error:  unknown type code " << typeCode << "." << endl;
                    return false;
                }
                exists = true;
            } else {
                cout << "error: structure " << name << " not found." << endl;
                return false;
            }
    }

    Structure& str = registr[name];
    if (str.type != expectedType) {
        cout << "error: " << name << "has wrong type." << endl;
        return false;
    }

    HashSet* hs = static_cast<HashSet*>(str.data);
    
    if (cmd == "SETADD") {
        if (tokens.size() != 3) {
            cout << "error: SETADD requires exactly one value." << endl;
            return false;}

        int key;
        if (!parseInt(tokens[2], key)) {
            cout << "error: SETADD requires an int value." << endl;
            return false;}
        Hadd(hs, key);
        return true;
    }
    if (cmd == "SETDEL") {
        if (tokens.size() != 3) {
            cout << "error: SETDEL requires exactly one value." << endl;
            return false;}
        int key;
        if (!parseInt(tokens[2], key)) {
            cout << "error: SETDEL requires an int value." << endl;
            return false;}
        bool ok = Hdel(hs, key);
        cout << (ok ? "success." : "error: value not found") << endl;
        return ok;
    }
    if (cmd == "SET_AT") {
        if (tokens.size() != 3) {
            cout << "error: SET_AT requires exactly one value." << endl;
            return false;}
        int key;
        if (!parseInt(tokens[2], key)) {
            cout << "error: SET_AT requires an int value." << endl;
            return false;}
        cout << (H_at(hs, key) ? "true" : "false") << endl;
        return true;
    }

    cout << "error: unknown command " << cmd << endl;
    return false;
}

bool loadFromFile (const string& filename){
    fstream fs;
    fs.open(filename);

    if (!fs.is_open()) return false;

    string line;
    while (getline(fs, line)){
        if (line.empty()) continue;

        executeCmd(line);
    }
    fs.close();
    return true;
}

bool saveToFile (const string& filename){
    ofstream out;
    out.open(filename);

    if (!out.is_open()) return false;

    for (auto& pair : registr) {
        string name = pair.first;
        Structure& str = pair.second;

        if (str.type == SET) {
            HashSet* hs = static_cast<HashSet*>(str.data);
            vector<int> keys = Hget(hs);
            for (const int& k : keys)
                out << "SETADD " << name << " " << k << endl;
        }
    }
    out.close();
    return true;
}

bool isModified(const string& query) {
    return query.find("DEL") != string::npos 
    || query.find("ADD") != string::npos;
}

void clearRegistr(){
    for (auto& pair : registr) {
        Structure& str = pair.second;
        if (str.type == SET) {
            HashSet* hs = static_cast<HashSet*>(str.data);
            Hclear(hs);
            delete hs;
        }
    }
    registr.clear();
}

int main(int argc, char* argv[]) {
    string filename = "file.data";
    string query = "";

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--file" && i + 1 < argc) {
            filename = argv[++i];
        }
        else if (arg == "--query" && i + 1 < argc) {
            query = argv[++i];
        }
        else {
            cout << "error: unknown argument " << arg << endl;
            return 1;
        }
    }
    loadFromFile(filename);

    if (!query.empty()) {
        bool ok = executeCmd(query);
        if (ok && isModified(query)) {
            saveToFile(filename);
        }
    } else {
        cout << "no query provided. use --query \"COMMAND\"." << endl;
    }

    clearRegistr();
    return 0;
}

// cd ~/прога3_сем/2LR/set
//g++ hashSet.cpp main.cpp -o set
/*
./set --file test.data --query 'SETADD myset 5'
./set --file test.data --query 'SETADD myset 10'
./set --file test.data --query 'SETADD myset 15'
./set --file test.data --query 'SETADD myset 3'
./set --file test.data --query 'SETADD myset -5'

./set --file test.data --query 'SETADD myset 5'

./set --file test.data --query 'SETDEL myset 5'
./set --file test.data --query 'SETDEL myset 999'

./set --file test.data --query 'SET_AT myset 20'
./set --file test.data --query 'SET_AT myset 10'
./set --file test.data --query 'SET_AT myset 20'
*/