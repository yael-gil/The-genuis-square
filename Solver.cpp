// Solver.cpp
#include "Solver.h"
#include <chrono>
#include <set>
#include <algorithm>

Solver::Solver() {
    precomputePlacements();
}

uint64_t Solver::computeAdjacentMask(uint64_t pieceMask) {
    uint64_t adj = 0ULL;
    for (int idx = 0; idx < 36; ++idx) {
        if ((pieceMask & (1ULL << idx)) == 0) continue;
        int r = idx / 6;
        int c = idx % 6;
        if (r > 0) adj |= (1ULL << ((r - 1) * 6 + c));
        if (r < 5) adj |= (1ULL << ((r + 1) * 6 + c));
        if (c > 0) adj |= (1ULL << (r * 6 + (c - 1)));
        if (c < 5) adj |= (1ULL << (r * 6 + (c + 1)));
    }
    return adj & ~pieceMask;
}

void Solver::precomputePlacements() {
    Board tempBoard;
    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        allPlacements[id].clear();
        std::set<std::vector<Point>> uniqueOrientations;
        Piece p = tempBoard.getPiece(id);

        for (int flipPass = 0; flipPass < 2; ++flipPass) {
            for (int rot = 0; rot < 4; ++rot) {
                std::vector<Point> sortedCells = p.getCells();
                std::sort(sortedCells.begin(), sortedCells.end());
                uniqueOrientations.insert(sortedCells);
                p.rotate90();
            }
            p.flip();
        }

        for (const auto& orient : uniqueOrientations) {
            for (int r = 0; r < Board::SIZE; ++r) {
                for (int c = 0; c < Board::SIZE; ++c) {
                    bool fits = true;
                    uint64_t mask = 0ULL;
                    std::vector<Point> placedCells;

                    for (const auto& cell : orient) {
                        int br = r + cell.r;
                        int bc = c + cell.c;
                        if (br < 0 || br >= Board::SIZE || bc < 0 || bc >= Board::SIZE) {
                            fits = false;
                            break;
                        }
                        int bitIdx = br * Board::SIZE + bc;
                        mask |= (1ULL << bitIdx);
                        placedCells.push_back({ br, bc });
                    }

                    if (fits) {
                        allPlacements[id].push_back({ mask, computeAdjacentMask(mask), placedCells });
                    }
                }
            }
        }
    }
}

static bool isRestrictedForDifficulty(int pieceId, Difficulty diff) {
    switch (diff) {
        case Difficulty::Beginner:  return false;
        case Difficulty::Junior:    return (pieceId == 1 || pieceId == 2);
        case Difficulty::Advanced:  return (pieceId == 1 || pieceId == 2 || pieceId == 3);
        case Difficulty::Expert:    return (pieceId == 2 || pieceId == 3 || pieceId == 4);
        case Difficulty::Champions: return (pieceId == 1 || pieceId == 2 || pieceId == 3 || pieceId == 4);
    }
    return false;
}

bool Solver::backtrack(uint64_t boardMask,
                       uint64_t restrictedOccupiedMask,
                       int usedPiecesBitmask,
                       Difficulty diff,
                       std::vector<SolvedPiecePlacement>& currentSolution) const {
    if (boardMask == FULL_BOARD_MASK) {
        return true;
    }

    // Find the first empty cell (lowest unset bit) for aggressive pruning
    int firstEmptyBit = __builtin_ctzll(~boardMask);
    uint64_t targetBitMask = (1ULL << firstEmptyBit);

    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        if (usedPiecesBitmask & (1 << id)) continue;

        bool restricted = isRestrictedForDifficulty(id, diff);

        for (const auto& opt : allPlacements[id]) {
            if ((opt.mask & targetBitMask) == 0) continue;
            if ((opt.mask & boardMask) != 0) continue;

            // Enforce adjacency restriction if piece is restricted in current difficulty
            if (restricted && (opt.adjacentMask & restrictedOccupiedMask) != 0) {
                continue;
            }

            currentSolution.push_back({ id, opt.cells });
            uint64_t nextRestrictedMask = restricted ? (restrictedOccupiedMask | opt.mask) : restrictedOccupiedMask;

            if (backtrack(boardMask | opt.mask, nextRestrictedMask, usedPiecesBitmask | (1 << id), diff, currentSolution)) {
                return true;
            }
            currentSolution.pop_back();
        }
    }

    return false;
}

SolveResult Solver::solve(const Board& board) const {
    auto startTime = std::chrono::high_resolution_clock::now();

    uint64_t boardMask = 0ULL;
    uint64_t restrictedOccupiedMask = 0ULL;
    int usedPiecesBitmask = 0;
    Difficulty diff = board.getDifficulty();

    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            int val = board.getCell(r, c);
            if (val != static_cast<int>(CellState::Empty)) {
                uint64_t bit = (1ULL << (r * Board::SIZE + c));
                boardMask |= bit;
                if (val >= 1 && val <= Board::NUM_PIECES) {
                    usedPiecesBitmask |= (1 << val);
                    if (isRestrictedForDifficulty(val, diff)) {
                        restrictedOccupiedMask |= bit;
                    }
                }
            }
        }
    }

    std::vector<SolvedPiecePlacement> solution;
    bool ok = backtrack(boardMask, restrictedOccupiedMask, usedPiecesBitmask, diff, solution);

    auto endTime = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    return { ok, ms, solution };
}