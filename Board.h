// Board.h
#pragma once
#include "Types.h"
#include "Piece.h"
#include <array>
#include <vector>

class Board {
public:
    static constexpr int SIZE = 6;
    static constexpr int NUM_PIECES = 9;
    static constexpr int NUM_DICE = 7;

private:
    std::array<std::array<int, SIZE>, SIZE> grid; // 0 = Empty, -1 = Blocker, 1..9 = Piece ID
    std::vector<Piece> pieces;                    // All 9 puzzle pieces
    std::array<bool, NUM_PIECES + 1> placedPieces; // Tracks which piece IDs are currently on the board

    // Official 7 dice configurations (each die has 6 unique coordinates)
    static const std::array<std::array<Point, 6>, NUM_DICE> DICE;

    void initPieces();


    Difficulty currentDifficulty = Difficulty::Beginner;



public:
    Board();

    // Resets the board and clears all placed pieces and blockers
    void clear();

    // Sets blockers at specific coordinates (useful for multiplayer sync or testing)
    void setBlockers(const std::vector<Point>& blockerCoords);

    // Rolls the 7 official dice and places the resulting blockers on the board
    void rollDiceAndPlaceBlockers();

    // Checks if a piece can be legally placed at anchor (targetR, targetC)
    bool canPlacePiece(int pieceId, int targetR, int targetC) const;

    // Places a piece on the board if valid; returns true on success
    bool placePiece(int pieceId, int targetR, int targetC);

    // Removes a placed piece from the board by its ID; returns true if it was found and removed
    bool removePiece(int pieceId);

    // Checks if all 29 remaining cells are filled (win condition)
    bool isSolved() const;

    // Returns true if the piece is restricted from touching other restricted pieces in the current difficulty
    bool isRestrictedPiece(int pieceId) const;

    // Accessors for UI / Console rendering and piece manipulation
    int getCell(int r, int c) const { return grid[r][c]; }
    Piece& getPiece(int pieceId) { return pieces[pieceId - 1]; }
    const Piece& getPiece(int pieceId) const { return pieces[pieceId - 1]; }
    bool isPiecePlaced(int pieceId) const { return placedPieces[pieceId]; }

    // Prints the current board state to the console
    void printConsole() const;

    // Difficulty management
    void setDifficulty(Difficulty diff) { currentDifficulty = diff; }
    Difficulty getDifficulty() const { return currentDifficulty; }

    PlacementError checkPlacementError(int pieceId, int targetR, int targetC) const;

    
};


    