// Solver.h
#pragma once
#include "Board.h"
#include <vector>
#include <array>
#include <cstdint>

struct SolvedPiecePlacement {
    int pieceId;
    std::vector<Point> boardCells;
};

struct SolveResult {
    bool solved;
    double elapsedMs;
    std::vector<SolvedPiecePlacement> placements;
};

class Solver {
private:
    static constexpr uint64_t FULL_BOARD_MASK = (1ULL << 36) - 1;

    struct PlacementOption {
        uint64_t mask;         // Bitmask of cells occupied by this piece placement
        uint64_t adjacentMask; // Bitmask of orthogonally adjacent cells around this placement
        std::vector<Point> cells;
    };

    // Precomputed valid placements for each piece (1..9)
    std::array<std::vector<PlacementOption>, Board::NUM_PIECES + 1> allPlacements;

    void precomputePlacements();
    static uint64_t computeAdjacentMask(uint64_t pieceMask);

    bool backtrack(uint64_t boardMask,
                   uint64_t restrictedOccupiedMask,
                   int usedPiecesBitmask,
                   Difficulty diff,
                   std::vector<SolvedPiecePlacement>& currentSolution) const;

public:
    Solver();
    SolveResult solve(const Board& board) const;
};