#pragma once
#include <string>
#include <vector>
#include <map>
#include "hashSet.h"

enum StructType {
    SET
};

struct Structure {
    StructType type;
    void* data;
};

extern std::map<std::string, Structure> registr;
bool loadFromFile(const std::string& filename);
bool saveToFile(const std::string& filename);
bool executeCmd(const std::string& query);
bool isModified(const std::string& query);
std::vector<std::string> parseQuery(const std::string& query);
void clearRegistr();