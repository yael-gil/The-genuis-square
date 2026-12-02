// Board.cpp
#include "Board.h"
#include <iostream>
#include <random>

// Official Genius Square 7 dice faces (0-indexed: Row 0=A..5=F, Col 0=1..5=6)
// Guarantees all 62,208 possible dice combinations are 100% solvable
const std::array<std::array<Point, 6>, Board::NUM_DICE> Board::DICE = {{
    {{ {0, 0}, {2, 0}, {3, 0}, {3, 1}, {4, 1}, {5, 2} }}, // Die 1: A1, C1, D1, D2, E2, F3
    {{ {0, 1}, {1, 0}, {1, 1}, {1, 2}, {2, 1}, {0, 2} }}, // Die 2: A2, B1, B2, B3, C2, A3
    {{ {1, 3}, {2, 2}, {2, 3}, {3, 2}, {3, 3}, {4, 2} }}, // Die 3: B4, C3, C4, D3, D4, E3
    {{ {0, 4}, {0, 4}, {1, 5}, {4, 0}, {5, 1}, {5, 1} }}, // Die 4: A5, A5, B6, E1, F2, F2
    {{ {0, 3}, {1, 4}, {2, 4}, {2, 5}, {3, 5}, {5, 5} }}, // Die 5: A4, B5, C5, C6, D6, F6
    {{ {3, 4}, {4, 3}, {4, 4}, {4, 5}, {5, 3}, {5, 4} }}, // Die 6: D5, E4, E5, E6, F4, F5
    {{ {0, 5}, {0, 5}, {0, 5}, {5, 0}, {5, 0}, {5, 0} }}  // Die 7: A6, A6, A6, F1, F1, F1
}};

Board::Board() {
    initPieces();
    clear();
}

void Board::initPieces() {
    pieces.clear();
    // 1. Monomino (1 cell)
    pieces.emplace_back(1, "I1", std::vector<Point>{{0, 0}});
    // 2. Domino (2 cells)
    pieces.emplace_back(2, "I2", std::vector<Point>{{0, 0}, {0, 1}});
    // 3. Straight Tromino (3 cells)
    pieces.emplace_back(3, "I3", std::vector<Point>{{0, 0}, {0, 1}, {0, 2}});
    // 4. L-Tromino (3 cells)
    pieces.emplace_back(4, "L3", std::vector<Point>{{0, 0}, {1, 0}, {1, 1}});
    // 5. Straight Tetromino (4 cells)
    pieces.emplace_back(5, "I4", std::vector<Point>{{0, 0}, {0, 1}, {0, 2}, {0, 3}});
    // 6. Square Tetromino (4 cells)
    pieces.emplace_back(6, "O4", std::vector<Point>{{0, 0}, {0, 1}, {1, 0}, {1, 1}});
    // 7. T-Tetromino (4 cells)
    pieces.emplace_back(7, "T4", std::vector<Point>{{0, 0}, {0, 1}, {0, 2}, {1, 1}});
    // 8. L-Tetromino (4 cells)
    pieces.emplace_back(8, "L4", std::vector<Point>{{0, 0}, {1, 0}, {2, 0}, {2, 1}});
    // 9. Z-Tetromino (4 cells)
    pieces.emplace_back(9, "Z4", std::vector<Point>{{0, 0}, {0, 1}, {1, 1}, {1, 2}});
}

void Board::clear() {
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            grid[r][c] = static_cast<int>(CellState::Empty);
        }
    }
    placedPieces.fill(false);
}

void Board::setBlockers(const std::vector<Point>& blockerCoords) {
    clear();
    for (const auto& p : blockerCoords) {
        if (p.r >= 0 && p.r < SIZE && p.c >= 0 && p.c < SIZE) {
            grid[p.r][p.c] = static_cast<int>(CellState::Blocker);
        }
    }
}

void Board::rollDiceAndPlaceBlockers() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 5);

    std::vector<Point> rolledBlockers;
    rolledBlockers.reserve(NUM_DICE);

    for (int i = 0; i < NUM_DICE; ++i) {
        int face = dis(gen);
        rolledBlockers.push_back(DICE[i][face]);
    }

    setBlockers(rolledBlockers);
}

bool Board::canPlacePiece(int pieceId, int targetR, int targetC) const {
    if (pieceId < 1 || pieceId > NUM_PIECES || placedPieces[pieceId]) {
        return false;
    }

    const Piece& piece = getPiece(pieceId);
    for (const auto& cell : piece.getCells()) {
        int boardR = targetR + cell.r;
        int boardC = targetC + cell.c;

        // Check board boundaries
        if (boardR < 0 || boardR >= SIZE || boardC < 0 || boardC >= SIZE) {
            return false;
        }

        // Check if cell is already occupied by a blocker or another piece
        if (grid[boardR][boardC] != static_cast<int>(CellState::Empty)) {
            return false;
        }
    }

    return true;
}

bool Board::placePiece(int pieceId, int targetR, int targetC) {
    if (!canPlacePiece(pieceId, targetR, targetC)) {
        return false;
    }

    const Piece& piece = getPiece(pieceId);
    for (const auto& cell : piece.getCells()) {
        grid[targetR + cell.r][targetC + cell.c] = pieceId;
    }

    placedPieces[pieceId] = true;
    return true;
}

bool Board::removePiece(int pieceId) {
    if (pieceId < 1 || pieceId > NUM_PIECES || !placedPieces[pieceId]) {
        return false;
    }

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (grid[r][c] == pieceId) {
                grid[r][c] = static_cast<int>(CellState::Empty);
            }
        }
    }

    placedPieces[pieceId] = false;
    return true;
}

bool Board::isSolved() const {
    for (int i = 1; i <= NUM_PIECES; ++i) {
        if (!placedPieces[i]) {
            return false;
        }
    }
    return true;
}

void Board::printConsole() const {
    std::cout << "\n    1 2 3 4 5 6\n";
    std::cout << "  +-------------+\n";
    for (int r = 0; r < SIZE; ++r) {
        char rowLabel = 'A' + r;
        std::cout << rowLabel << " | ";
        for (int c = 0; c < SIZE; ++c) {
            int val = grid[r][c];
            if (val == static_cast<int>(CellState::Empty)) {
                std::cout << ". ";
            } else if (val == static_cast<int>(CellState::Blocker)) {
                std::cout << "# ";
            } else {
                std::cout << val << " ";
            }
        }
        std::cout << "|\n";
    }
    std::cout << "  +-------------+\n";
}