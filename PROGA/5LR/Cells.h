#pragma once

#include <SFML/Graphics.hpp>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

using namespace std;

class Cells {
public:
    bool flagged = false;

    virtual ~Cells() = default;
    virtual bool isOpen() const = 0;
    virtual bool isMine() const = 0;
    virtual unique_ptr<Cells> reveal(int nearby) const = 0;
    virtual char symbol() const = 0;
};


class OpenSafe : public Cells {
    int nearby;

public:
    explicit OpenSafe(int count) : nearby(count) {}

    bool isOpen() const override { return true; }
    bool isMine() const override { return false; }

    unique_ptr<Cells> reveal(int) const override {
        return make_unique<OpenSafe>(nearby);
    }

    char symbol() const override {
        return nearby == 0 ? ' ' : static_cast<char>('0' + nearby);
    }
};

class OpenMine : public Cells {
public:
    bool isOpen() const override { return true; }
    bool isMine() const override { return true; }

    unique_ptr<Cells> reveal(int) const override {
        return make_unique<OpenMine>();
    }

    char symbol() const override { return '*'; }
};

class ClosedSafe : public Cells {
public:
    bool isOpen() const override { return false; }
    bool isMine() const override { return false; }

    unique_ptr<Cells> reveal(int nearby) const override {
        return make_unique<OpenSafe>(nearby);
    }

    char symbol() const override { return flagged ? 'F' : ' '; }
};

class ClosedMine : public Cells {
public:
    bool isOpen() const override { return false; }
    bool isMine() const override { return true; }

    unique_ptr<Cells> reveal(int) const override {
        return make_unique<OpenMine>();
    }

    char symbol() const override { return flagged ? 'F' : ' '; }
};

struct Level {
    int cols;
    int rows;
    int mines;
};

enum class Result { Playing, Win, Loss };

