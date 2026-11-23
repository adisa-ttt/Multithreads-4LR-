#include <SFML/Graphics.hpp>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
#include "Cells.h"

class Game {
private:
    vector<unique_ptr<Cells>> field;
    bool generated = false;
    int safeOpend = 0;
    Result result = Result::Playing;

    vector<int> neighbors(int index) const {
        vector<int> nearby;
        int x = index%level.cols;
        int y = index/level.cols;
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dy == 0 && dx == 0) continue;
                int nx = x+dx;
                int ny = y+dy;
                if (nx >= 0 && nx < level.cols
                    && ny >= 0 && ny < level.rows) {
                    nearby.push_back(ny*level.cols+nx);
                }
            }
        }
        return nearby;
    }

    void generate(int first) {
        mt19937 random(random_device{}());
        uniform_int_distribution<int> pick(0, size()-1);
        int plased = 0;
        while (plased < level.mines) {
            int index = pick(random);
            if (index == first || field[index]->isMine()) {
                continue;
            }
            bool wasFlagged = field[index]->flagged;
            field[index] = make_unique<ClosedMine>();
            field[index]->flagged = wasFlagged;
            ++plased;
        }
        generated = true;
    }

    void openSafeArea (int index) {
        if (field[index]->isMine() || field[index]->flagged
            || field[index]->isOpen()) {
            return;
        }
        vector<int> nearby = neighbors(index);
        int mines = 0;
        for (int n :nearby) {
            if (field[n]->isMine()) {
                ++mines;
            }
        }
        field[index] = field[index]->reveal(mines);
        ++safeOpend;

        if (mines == 0) {
            for (auto n : nearby) {
                openSafeArea(n);
            }
        }
    }

    void winner() {
        if (generated && (safeOpend == size()-level.mines
                || foundMines() == level.mines)) {
            result = Result::Win;
        }
    }

public:
    const Level level;
    int size() { return level.cols*level.rows; }
    explicit Game(Level settings) : level(settings) {
        restart();
    }
    Result status() const { return result; }
    const Cells& cell(int index) const { return *field[index]; }

    int foundMines() const {
        int count = 0;
        for (const auto& cell : field) {
            if (cell->isMine() && cell->flagged) {
                ++count;
            }
        }
        return count;
    }

    void restart() {
        field.clear();
        for (int i = 0; i < size(); ++i) {
            field.push_back(make_unique<ClosedSafe>());
        }
        generated = false;
        safeOpend = 0;
        result = Result::Playing;
    }

    void toggleFlag(int index) {
        if (result != Result::Playing || field[index]->isOpen()) {
            return;
        }
        field[index]->flagged = !field[index]->flagged;
        winner();
    }

    void open(int index) {
        if (result != Result::Playing || field[index]->isOpen()
            || field[index]->flagged) {
            return;
        }
        if (!generated) {
            generate(index);
        }

        if (field[index]->isMine()) {
            field[index] = field[index]->reveal(0);
            result = Result::Loss;
            return;
        }
        openSafeArea(index);
        winner();
    }

};
