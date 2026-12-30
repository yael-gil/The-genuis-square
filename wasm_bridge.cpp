// wasm_bridge.cpp
// Lightweight C ABI bridge exposing the C++ Genius Square core (Piece, Board, Solver)
// to JavaScript via WebAssembly (Emscripten).

#include "Board.h"
#include "Solver.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define EXPORT_FN extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define EXPORT_FN extern "C"
#endif

namespace {

struct UndoSnapshot {
    std::array<std::array<int, Board::SIZE>, Board::SIZE> grid;
    std::array<bool, Board::NUM_PIECES + 1> placedPieces;
    std::array<std::vector<Point>, Board::NUM_PIECES + 1> pieceShapes;
};

Board gBoard;
Solver gSolver;
std::vector<UndoSnapshot> gUndoStack;
std::string gLastJson;

std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        if (c == '"' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

void pushUndoSnapshot() {
    UndoSnapshot snap;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            snap.grid[r][c] = gBoard.getCell(r, c);
        }
    }
    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        snap.placedPieces[id] = gBoard.isPiecePlaced(id);
        snap.pieceShapes[id] = gBoard.getPiece(id).getCells();
    }
    gUndoStack.push_back(std::move(snap));
    if (gUndoStack.size() > 100) {
        gUndoStack.erase(gUndoStack.begin());
    }
}

bool orientPieceToTarget(Piece& piece, std::vector<Point> targetCells) {
    std::sort(targetCells.begin(), targetCells.end());
    for (int flipPass = 0; flipPass < 2; ++flipPass) {
        for (int rot = 0; rot < 4; ++rot) {
            std::vector<Point> cur = piece.getCells();
            std::sort(cur.begin(), cur.end());
            if (cur == targetCells) {
                return true;
            }
            piece.rotate90();
        }
        piece.flip();
    }
    return false;
}

bool applySolvedPiece(const SolvedPiecePlacement& placement) {
    if (placement.boardCells.empty()) return false;

    int minR = Board::SIZE;
    int minC = Board::SIZE;
    for (const auto& cell : placement.boardCells) {
        minR = std::min(minR, cell.r);
        minC = std::min(minC, cell.c);
    }

    std::vector<Point> rel;
    rel.reserve(placement.boardCells.size());
    for (const auto& cell : placement.boardCells) {
        rel.push_back({ cell.r - minR, cell.c - minC });
    }

    Piece& piece = gBoard.getPiece(placement.pieceId);
    if (!orientPieceToTarget(piece, std::move(rel))) {
        return false;
    }
    return gBoard.placePiece(placement.pieceId, minR, minC);
}

std::string buildBlockersCsv() {
    std::string out;
    bool first = true;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (gBoard.getCell(r, c) == static_cast<int>(CellState::Blocker)) {
                if (!first) out += ",";
                out += std::to_string(r) + "," + std::to_string(c);
                first = false;
            }
        }
    }
    return out;
}

std::string buildCellsCsv() {
    std::string out;
    out.reserve(Board::SIZE * Board::SIZE * 3);
    bool first = true;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (!first) out += ",";
            out += std::to_string(gBoard.getCell(r, c));
            first = false;
        }
    }
    return out;
}

} // namespace

EXPORT_FN void engine_init() {
    gUndoStack.clear();
    gBoard.setDifficulty(Difficulty::Beginner);
    gBoard.rollDiceAndPlaceBlockers();
}

EXPORT_FN void engine_roll_dice() {
    gUndoStack.clear();
    gBoard.rollDiceAndPlaceBlockers();
}

EXPORT_FN void engine_set_blockers(const char* coordsCsv) {
    gUndoStack.clear();
    std::vector<Point> blockers;
    if (coordsCsv && coordsCsv[0] != '\0') {
        std::string s(coordsCsv);
        std::vector<int> nums;
        size_t pos = 0;
        while (pos < s.size()) {
            size_t comma = s.find(',', pos);
            std::string tok = (comma == std::string::npos) ? s.substr(pos) : s.substr(pos, comma - pos);
            nums.push_back(std::atoi(tok.c_str()));
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
        for (size_t i = 0; i + 1 < nums.size(); i += 2) {
            blockers.push_back({ nums[i], nums[i + 1] });
        }
    }
    gBoard.setBlockers(blockers);
}

EXPORT_FN void engine_clear_pieces() {
    bool anyPlaced = false;
    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        if (gBoard.isPiecePlaced(id)) {
            anyPlaced = true;
            break;
        }
    }
    if (anyPlaced) {
        pushUndoSnapshot();
        for (int id = 1; id <= Board::NUM_PIECES; ++id) {
            gBoard.removePiece(id);
        }
    }
}

EXPORT_FN void engine_set_difficulty(int diff) {
    if (diff < 0 || diff > 4) diff = 0;
    gBoard.setDifficulty(static_cast<Difficulty>(diff));
    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        gBoard.removePiece(id);
    }
    gUndoStack.clear();
}

EXPORT_FN int engine_get_difficulty() {
    return static_cast<int>(gBoard.getDifficulty());
}

EXPORT_FN void engine_rotate_piece(int pieceId) {
    if (pieceId >= 1 && pieceId <= Board::NUM_PIECES) {
        gBoard.getPiece(pieceId).rotate90();
    }
}

EXPORT_FN void engine_flip_piece(int pieceId) {
    if (pieceId >= 1 && pieceId <= Board::NUM_PIECES) {
        gBoard.getPiece(pieceId).flip();
    }
}

EXPORT_FN int engine_check_placement(int pieceId, int targetR, int targetC) {
    return static_cast<int>(gBoard.checkPlacementError(pieceId, targetR, targetC));
}

EXPORT_FN int engine_place_piece(int pieceId, int targetR, int targetC) {
    if (!gBoard.canPlacePiece(pieceId, targetR, targetC)) {
        return 0;
    }
    pushUndoSnapshot();
    return gBoard.placePiece(pieceId, targetR, targetC) ? 1 : 0;
}

EXPORT_FN int engine_remove_piece(int pieceId, int recordUndo) {
    if (pieceId < 1 || pieceId > Board::NUM_PIECES || !gBoard.isPiecePlaced(pieceId)) {
        return 0;
    }
    if (recordUndo) {
        pushUndoSnapshot();
    }
    return gBoard.removePiece(pieceId) ? 1 : 0;
}

EXPORT_FN int engine_can_undo() {
    return gUndoStack.empty() ? 0 : 1;
}

EXPORT_FN int engine_undo() {
    if (gUndoStack.empty()) return 0;
    UndoSnapshot snap = std::move(gUndoStack.back());
    gUndoStack.pop_back();

    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        gBoard.removePiece(id);
    }

    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        Piece& piece = gBoard.getPiece(id);
        orientPieceToTarget(piece, snap.pieceShapes[id]);

        if (snap.placedPieces[id]) {
            int minR = Board::SIZE;
            int minC = Board::SIZE;
            for (int r = 0; r < Board::SIZE; ++r) {
                for (int c = 0; c < Board::SIZE; ++c) {
                    if (snap.grid[r][c] == id) {
                        minR = std::min(minR, r);
                        minC = std::min(minC, c);
                    }
                }
            }
            if (minR < Board::SIZE && minC < Board::SIZE) {
                gBoard.placePiece(id, minR, minC);
            }
        }
    }
    return 1;
}

EXPORT_FN const char* engine_hint_json() {
    SolveResult res = gSolver.solve(gBoard);
    std::ostringstream oss;
    if (!res.solved || res.placements.empty()) {
        char msBuf[32];
        std::snprintf(msBuf, sizeof(msBuf), "%.3f", res.elapsedMs);
        oss << "{\"ok\":false,\"elapsedMs\":" << msBuf << ",\"pieceId\":-1}";
        gLastJson = oss.str();
        return gLastJson.c_str();
    }

    pushUndoSnapshot();
    const SolvedPiecePlacement& hint = res.placements.front();
    bool applied = applySolvedPiece(hint);
    if (!applied && !gUndoStack.empty()) {
        gUndoStack.pop_back();
    }

    char msBuf[32];
    std::snprintf(msBuf, sizeof(msBuf), "%.3f", res.elapsedMs);
    oss << "{\"ok\":" << (applied ? "true" : "false")
        << ",\"elapsedMs\":" << msBuf
        << ",\"pieceId\":" << (applied ? hint.pieceId : -1) << "}";
    gLastJson = oss.str();
    return gLastJson.c_str();
}

EXPORT_FN const char* engine_auto_solve_json() {
    SolveResult res = gSolver.solve(gBoard);
    char msBuf[32];
    std::snprintf(msBuf, sizeof(msBuf), "%.3f", res.elapsedMs);

    std::ostringstream oss;
    if (!res.solved) {
        oss << "{\"ok\":false,\"elapsedMs\":" << msBuf << ",\"placedCount\":0}";
        gLastJson = oss.str();
        return gLastJson.c_str();
    }

    pushUndoSnapshot();
    int placedCount = 0;
    for (const auto& placement : res.placements) {
        if (applySolvedPiece(placement)) {
            placedCount++;
        }
    }

    oss << "{\"ok\":true,\"elapsedMs\":" << msBuf
        << ",\"placedCount\":" << placedCount << "}";
    gLastJson = oss.str();
    return gLastJson.c_str();
}

EXPORT_FN const char* engine_get_state_json() {
    std::ostringstream oss;
    int filledCells = 0;

    oss << "{\"difficulty\":" << static_cast<int>(gBoard.getDifficulty())
        << ",\"solved\":" << (gBoard.isSolved() ? "true" : "false")
        << ",\"canUndo\":" << (gUndoStack.empty() ? "false" : "true")
        << ",\"grid\":[";

    for (int r = 0; r < Board::SIZE; ++r) {
        if (r > 0) oss << ",";
        oss << "[";
        for (int c = 0; c < Board::SIZE; ++c) {
            if (c > 0) oss << ",";
            int val = gBoard.getCell(r, c);
            if (val >= 1) filledCells++;
            oss << val;
        }
        oss << "]";
    }

    oss << "],\"filledCells\":" << filledCells
        << ",\"blockersCsv\":\"" << buildBlockersCsv() << "\""
        << ",\"cellsCsv\":\"" << buildCellsCsv() << "\""
        << ",\"pieces\":[";

    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        if (id > 1) oss << ",";
        const Piece& p = gBoard.getPiece(id);
        oss << "{\"id\":" << p.getId()
            << ",\"name\":\"" << jsonEscape(p.getName()) << "\""
            << ",\"placed\":" << (gBoard.isPiecePlaced(id) ? "true" : "false")
            << ",\"restricted\":" << (gBoard.isRestrictedPiece(id) ? "true" : "false")
            << ",\"cells\":[";
        const auto& cells = p.getCells();
        for (size_t i = 0; i < cells.size(); ++i) {
            if (i > 0) oss << ",";
            oss << "[" << cells[i].r << "," << cells[i].c << "]";
        }
        oss << "]}";
    }

    oss << "]}";
    gLastJson = oss.str();
    return gLastJson.c_str();
}
