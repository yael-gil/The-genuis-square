// Piece.h
#pragma once
#include "Types.h"
#include <vector>
#include <string>

class Piece {
private:
    int id;                     // Unique identifier (1 to 9)
    std::string name;           // Readable name for console debugging (e.g., "I4", "L4", "T4")
    std::vector<Point> cells;   // Relative coordinates of the piece's cells

    // Helper function to shift the piece back to the origin (0,0) after rotation or flip
    void normalize();

public:
    Piece(int id, const std::string& name, const std::vector<Point>& initialCells);

    int getId() const { return id; }
    std::string getName() const { return name; }
    const std::vector<Point>& getCells() const { return cells; }

    void rotate90(); // Rotate 90 degrees clockwise
    void flip();     // Horizontal mirror flip
};