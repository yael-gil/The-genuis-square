// Types.h
#pragma once

struct Point {
    int r; // Row index (0-5)
    int c; // Column index (0-5)

    bool operator==(const Point& other) const {
        return r == other.r && c == other.c;
    }
};

enum class CellState {
    Empty = 0,
    Blocker = -1
    // Positive integers (1 to 9) represent the ID of the placed piece
};