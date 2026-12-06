// Types.h
#pragma once

struct Point {
    int r; // Row: 0-5
    int c; // Col: 0-5

    bool operator==(const Point& other) const {
        return r == other.r && c == other.c;
    }

    bool operator<(const Point& other) const {
        return (r != other.r) ? (r < other.r) : (c < other.c);
    }
};

enum class CellState {
    Empty = 0,
    Blocker = -1
    // Positive integers (1 to 9) represent the ID of the placed piece
};

enum class Difficulty {
    Beginner = 0,  // All pieces can touch freely
    Junior = 1,    // Pieces 1 and 2 cannot be orthogonally adjacent
    Advanced = 2,  // Pieces 1, 2, and 3 cannot be orthogonally adjacent
    Expert = 3,    // Pieces 2, 3, and 4 cannot be orthogonally adjacent
    Champions = 4  // Pieces 1, 2, 3, and 4 cannot be orthogonally adjacent
};

enum class PlacementError {
    None = 0,
    OutOfBounds,
    CellOccupied,
    AdjacencyRuleViolated
};