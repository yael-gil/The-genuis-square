// main.cpp
#include "Board.h"
#include <iostream>
#include <string>

void printPiecePreview(const Piece& piece) {
    char preview[4][4];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            preview[r][c] = ' ';

    for (const auto& cell : piece.getCells()) {
        preview[cell.r][cell.c] = '#';
    }

    std::cout << "Piece " << piece.getId() << " (" << piece.getName() << "):\n";
    for (int r = 0; r < 4; ++r) {
        bool rowHasContent = false;
        for (int c = 0; c < 4; ++c) {
            if (preview[r][c] == '#') rowHasContent = true;
        }
        if (rowHasContent) {
            std::cout << "  ";
            for (int c = 0; c < 4; ++c) std::cout << preview[r][c] << ' ';
            std::cout << '\n';
        }
    }
}

int main() {
    Board board;
    board.rollDiceAndPlaceBlockers();

    while (true) {
        board.printConsole();

        if (board.isSolved()) {
            std::cout << "\nCongratulations! You solved the board!\n";
            break;
        }

        std::cout << "Available pieces: ";
        for (int i = 1; i <= Board::NUM_PIECES; ++i) {
            if (!board.isPiecePlaced(i)) {
                std::cout << i << "(" << board.getPiece(i).getName() << ") ";
            }
        }
        std::cout << "\nCommands:\n";
        std::cout << "  p <id> <row A-F> <col 1-6>  -> Place piece (e.g., p 5 A 1)\n";
        std::cout << "  r <id>                      -> Rotate piece 90 deg clockwise\n";
        std::cout << "  f <id>                      -> Flip piece horizontally\n";
        std::cout << "  x <id>                      -> Remove piece from board\n";
        std::cout << "  n                           -> New dice roll\n";
        std::cout << "  q                           -> Quit\n> ";

        char cmd;
        std::cin >> cmd;

        if (cmd == 'q' || cmd == 'Q') {
            break;
        } else if (cmd == 'n' || cmd == 'N') {
            board.rollDiceAndPlaceBlockers();
        } else if (cmd == 'r' || cmd == 'R') {
            int id;
            std::cin >> id;
            if (id >= 1 && id <= Board::NUM_PIECES) {
                board.getPiece(id).rotate90();
                printPiecePreview(board.getPiece(id));
            }
        } else if (cmd == 'f' || cmd == 'F') {
            int id;
            std::cin >> id;
            if (id >= 1 && id <= Board::NUM_PIECES) {
                board.getPiece(id).flip();
                printPiecePreview(board.getPiece(id));
            }
        } else if (cmd == 'x' || cmd == 'X') {
            int id;
            std::cin >> id;
            if (!board.removePiece(id)) {
                std::cout << "Piece is not on the board.\n";
            }
        } else if (cmd == 'p' || cmd == 'P') {
            int id, col;
            char rowChar;
            std::cin >> id >> rowChar >> col;
            int r = std::toupper(rowChar) - 'A';
            int c = col - 1;

            if (!board.placePiece(id, r, c)) {
                std::cout << "Invalid placement! Check bounds, blockers, or if piece is already placed.\n";
            }
        }
    }

    return 0;
}