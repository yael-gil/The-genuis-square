// Piece.cpp
#include "Piece.h"
#include <algorithm>

Piece::Piece(int id, const std::string& name, const std::vector<Point>& initialCells)
    : id(id), name(name), cells(initialCells) {
    normalize();
}

void Piece::normalize() {
    if (cells.empty()) return;

    int minR = cells[0].r;
    int minC = cells[0].c;

    for (const auto& p : cells) {
        minR = std::min(minR, p.r);
        minC = std::min(minC, p.c);
    }

    for (auto& p : cells) {
        p.r -= minR;
        p.c -= minC;
    }
}

void Piece::rotate90() {
    for (auto& p : cells) {
        int oldR = p.r;
        p.r = p.c;
        p.c = -oldR;
    }
    normalize();
}

void Piece::flip() {
    for (auto& p : cells) {
        p.c = -p.c;
    }
    normalize();
}