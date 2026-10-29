#pragma once
#define HASH_MOD 0
#define HASH_FOLD 1

inline int foldFunc(int key, int size) {
    if (size <= 0) return 0;

    unsigned int k = (unsigned int) key;

    std::string s = std::to_string(key);
    int len = s.length();
    int part1 = (len+2) / 3;
    int part2 = (len-part1+1) / 3;
    int part3 = len-part2-part1;

    int p1 = std::stoi(s.substr(0, part1));
    int p2 = (part2 > 0) ? std::stoi(s.substr(part1, part2)) : 0;
    int p3 = (part3 > 0) ? std::stoi(s.substr(part1+part2, part3)) : 0;

    unsigned int sum = p1+p2+p3;
    return sum%size;
}