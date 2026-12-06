// GameUI.cpp
#include "GameUI.h"
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <algorithm>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

GameUI::GameUI()
    : currentTheme(ThemeMode::LightWood),
      currentLang(Language::Hebrew),
      customFontLoaded(false),
      activeProfileName("Player1"),
      isProfileModalOpen(true),
      isStartupScreen(true),
      shouldExitGame(false),
      isMultiplayerModalOpen(false),
      matchStarted(false),
      matchOutcome(0),
      opponentFinalTime(0.0),
      heldPieceId(-1),
      dragOffset{ 0.0f, 0.0f },
      pickupMousePos{ 0.0f, 0.0f },
      isClickHoldMode(false),
      solvedByAutoSolver(false),
      solverStatusTimer(0.0f),
      elapsedTime(0.0),
      timerRunning(false),
      winSoundPlayed(false),
      shakeTimer(0.0f),
      blockerAnimTimer(0.35f),
      placeFlashTimer(0.0f),
      lastPlacedPieceId(-1),
      displayedProgress(0.0f) {
    initFont();
    initColors();
    initSounds();
    loadProfiles();
    updateControlRects();
}

GameUI::~GameUI() {
    if (customFontLoaded) {
        UnloadFont(uiFont);
    }
    UnloadSound(sfxPlace);
    UnloadSound(sfxRotate);
    UnloadSound(sfxInvalid);
    UnloadSound(sfxWin);
}

// --- Dynamic RTL (Hebrew) / LTR (English) Layout Anchors ---

float GameUI::getBoardOffsetX() const {
    return (currentLang == Language::Hebrew) ? 620.0f : 85.0f;
}

float GameUI::getBoardOffsetY() const {
    return 142.0f;
}

float GameUI::getSidePanelX() const {
    return (currentLang == Language::Hebrew) ? 75.0f : 610.0f;
}

Vector2 GameUI::getTrayPieceBasePos(int id) const {
    int index = id - 1;
    int col = index % 3;
    int row = index / 3;
    float baseX = getSidePanelX() + 20.0f;
    float baseY = 202.0f;
    return {
        baseX + col * 142.0f,
        baseY + row * 128.0f
    };
}

void GameUI::updateControlRects() {
    float panelX = getSidePanelX();
    float boardX = getBoardOffsetX();
    float boardRight = boardX + Board::SIZE * CELL_SIZE + 16.0f;

    // Top-row utility buttons aligned symmetrically over the side panel (total width = 445px)
    langButton    = { panelX,          26.0f, 64.0f,  36.0f };
    themeButton   = { panelX + 70.0f,  26.0f, 100.0f, 36.0f };
    resetButton   = { panelX + 176.0f, 26.0f, 84.0f,  36.0f };
    newRollButton = { panelX + 266.0f, 26.0f, 105.0f, 36.0f };
    quitButton    = { panelX + 377.0f, 26.0f, 68.0f,  36.0f };

    // Clean, non-overlapping top bar above the board: Profile | Difficulty | Online
    if (currentLang == Language::Hebrew) {
        profileButton    = { boardX - 16.0f,  18.0f, 122.0f, 32.0f };
        difficultyButton = { boardX + 112.0f, 18.0f, 136.0f, 32.0f };
        onlineButton     = { boardX + 254.0f, 18.0f, 92.0f,  32.0f };
    } else {
        onlineButton     = { boardRight - 360.0f, 18.0f, 92.0f,  32.0f };
        difficultyButton = { boardRight - 262.0f, 18.0f, 134.0f, 32.0f };
        profileButton    = { boardRight - 122.0f, 18.0f, 122.0f, 32.0f };
    }

    // Second-row action & solver buttons aligned symmetrically over the tray (total width = 445px)
    rotateButton = { panelX,          124.0f, 96.0f, 36.0f };
    flipButton   = { panelX + 101.0f, 124.0f, 84.0f, 36.0f };
    undoButton   = { panelX + 190.0f, 124.0f, 80.0f, 36.0f };
    hintButton   = { panelX + 275.0f, 124.0f, 80.0f, 36.0f };
    solveButton  = { panelX + 360.0f, 124.0f, 85.0f, 36.0f };
}

void GameUI::initFont() {
    std::vector<int> codepoints;
    for (int cp = 32; cp <= 126; ++cp) {
        codepoints.push_back(cp);
    }
    for (int cp = 0x05D0; cp <= 0x05EA; ++cp) {
        codepoints.push_back(cp);
    }

    const char* fontPaths[] = {
        "assets/DejaVuSans.ttf",
        "DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        "/mnt/c/Windows/Fonts/segoeui.ttf",
        "/mnt/c/Windows/Fonts/arial.ttf"
    };

    for (const char* path : fontPaths) {
        if (FileExists(path)) {
            uiFont = LoadFontEx(path, 28, codepoints.data(), static_cast<int>(codepoints.size()));
            if (uiFont.texture.id != 0) {
                SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
                customFontLoaded = true;
                return;
            }
        }
    }

    uiFont = GetFontDefault();
    customFontLoaded = false;
}

std::string GameUI::prepareVisualText(const std::string& logicalUtf8) {
    std::vector<std::string> glyphs;
    bool hasHebrew = false;

    for (size_t i = 0; i < logicalUtf8.size();) {
        unsigned char c = static_cast<unsigned char>(logicalUtf8[i]);
        size_t len = 1;
        if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;

        if (i + len > logicalUtf8.size()) len = 1;
        std::string g = logicalUtf8.substr(i, len);

        if (len == 2 && (c == 0xD6 || c == 0xD7)) {
            hasHebrew = true;
        }
        glyphs.push_back(g);
        i += len;
    }

    if (!hasHebrew) return logicalUtf8;

    auto isLtrRun = [](const std::string& g) {
        if (g.size() != 1) return false;
        unsigned char ch = static_cast<unsigned char>(g[0]);
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == ':' || ch == '/' || ch == '.';
    };

    std::reverse(glyphs.begin(), glyphs.end());

    size_t idx = 0;
    while (idx < glyphs.size()) {
        if (isLtrRun(glyphs[idx])) {
            size_t start = idx;
            while (idx < glyphs.size() && isLtrRun(glyphs[idx])) {
                ++idx;
            }
            std::reverse(glyphs.begin() + start, glyphs.begin() + idx);
        } else {
            if (glyphs[idx] == "(") glyphs[idx] = ")";
            else if (glyphs[idx] == ")") glyphs[idx] = "(";
            else if (glyphs[idx] == "[") glyphs[idx] = "]";
            else if (glyphs[idx] == "]") glyphs[idx] = "[";
            ++idx;
        }
    }

    std::string result;
    for (const auto& g : glyphs) result += g;
    return result;
}

void GameUI::popLastUtf8Char(std::string& str) {
    while (!str.empty()) {
        unsigned char last = static_cast<unsigned char>(str.back());
        str.pop_back();
        if ((last & 0xC0) != 0x80) break;
    }
}

size_t GameUI::countUtf8Chars(const std::string& str) {
    size_t count = 0;
    for (unsigned char c : str) {
        if ((c & 0xC0) != 0x80) ++count;
    }
    return count;
}

std::string GameUI::mapKeyToHebrewUtf8(int k) {
    switch (k) {
        case KEY_Q: return "/";
        case KEY_W: return "'";
        case KEY_E: return "\xD7\xA7"; // ק
        case KEY_R: return "\xD7\xA8"; // ר
        case KEY_T: return "\xD7\x90"; // א
        case KEY_Y: return "\xD7\x98"; // ט
        case KEY_U: return "\xD7\x95"; // ו
        case KEY_I: return "\xD7\x9F"; // ן
        case KEY_O: return "\xD7\x9D"; // ם
        case KEY_P: return "\xD7\xA4"; // פ
        case KEY_A: return "\xD7\xA9"; // ש
        case KEY_S: return "\xD7\x93"; // ד
        case KEY_D: return "\xD7\x92"; // ג
        case KEY_F: return "\xD7\x9B"; // כ
        case KEY_G: return "\xD7\xA2"; // ע
        case KEY_H: return "\xD7\x99"; // י
        case KEY_J: return "\xD7\x97"; // ח
        case KEY_K: return "\xD7\x9C"; // ל
        case KEY_L: return "\xD7\x9A"; // ך
        case KEY_SEMICOLON: return "\xD7\xA3"; // ף
        case KEY_Z: return "\xD7\x96"; // ז
        case KEY_X: return "\xD7\xA1"; // ס
        case KEY_C: return "\xD7\x91"; // ב
        case KEY_V: return "\xD7\x94"; // ה
        case KEY_B: return "\xD7\xA0"; // נ
        case KEY_N: return "\xD7\x9E"; // מ
        case KEY_M: return "\xD7\xA6"; // צ
        case KEY_COMMA: return "\xD7\xAA"; // ת
        case KEY_PERIOD: return "\xD7\xA5"; // ץ
        default: return "";
    }
}

void GameUI::drawTextSmooth(const std::string& text, float x, float y, float fontSize, Color color) const {
    float spacing = customFontLoaded ? 0.6f : 1.5f;
    auto it = visualTextCache.find(text);
    if (it == visualTextCache.end()) {
        it = visualTextCache.emplace(text, prepareVisualText(text)).first;
    }
    DrawTextEx(uiFont, it->second.c_str(), { std::round(x), std::round(y) }, fontSize, spacing, color);
}

void GameUI::drawButtonCentered(Rectangle rect, const std::string& label, float fontSize, Color bgColor, Color textColor) const {
    DrawRectangleRounded(rect, 0.25f, 4, bgColor);
    float spacing = customFontLoaded ? 0.6f : 1.5f;
    auto it = visualTextCache.find(label);
    if (it == visualTextCache.end()) {
        it = visualTextCache.emplace(label, prepareVisualText(label)).first;
    }
    Vector2 textSize = MeasureTextEx(uiFont, it->second.c_str(), fontSize, spacing);
    float tx = rect.x + (rect.width - textSize.x) * 0.5f;
    float ty = rect.y + (rect.height - textSize.y) * 0.5f;
    DrawTextEx(uiFont, it->second.c_str(), { std::round(tx), std::round(ty) }, fontSize, spacing, textColor);
}

void GameUI::initColors() {
    pieceColors[0] = { 180, 165, 145, 255 };
    pieceColors[1] = { 37, 99, 235, 255 };
    pieceColors[2] = { 133, 77, 14, 255 };
    pieceColors[3] = { 234, 88, 12, 255 };
    pieceColors[4] = { 126, 34, 206, 255 };
    pieceColors[5] = { 219, 39, 119, 255 };
    pieceColors[6] = { 22, 163, 74, 255 };
    pieceColors[7] = { 234, 179, 8, 255 };
    pieceColors[8] = { 6, 182, 212, 255 };
    pieceColors[9] = { 220, 38, 38, 255 };
}

Sound GameUI::createToneSound(float startFreq, float endFreq, float durationSec, float volume) {
    const int sampleRate = 44100;
    int sampleCount = static_cast<int>(sampleRate * durationSec);
    std::vector<int16_t> samples(sampleCount);

    float phase = 0.0f;
    for (int i = 0; i < sampleCount; ++i) {
        float t = static_cast<float>(i) / sampleCount;
        float freq = startFreq + (endFreq - startFreq) * t;
        float envelope = (1.0f - t) * (1.0f - t);

        phase += (2.0f * PI * freq) / sampleRate;
        float wave = std::sin(phase) * volume * envelope;
        samples[i] = static_cast<int16_t>(wave * 32767.0f);
    }

    Wave wave = { 0 };
    wave.frameCount = static_cast<unsigned int>(sampleCount);
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples.data();

    return LoadSoundFromWave(wave);
}

void GameUI::initSounds() {
    sfxPlace = createToneSound(380.0f, 560.0f, 0.09f, 0.25f);
    sfxRotate = createToneSound(520.0f, 460.0f, 0.05f, 0.15f);
    sfxInvalid = createToneSound(220.0f, 150.0f, 0.14f, 0.22f);
    sfxWin = createToneSound(440.0f, 880.0f, 0.45f, 0.30f);
}

// --- Profiles & Persistent Storage (Browser localStorage + Desktop file) ---


int GameUI::getActiveProfileIndex() const {
    for (int i = 0; i < static_cast<int>(profiles.size()); ++i) {
        if (profiles[i].name == activeProfileName) return i;
    }
    return 0;
}

void GameUI::sortProfilesForLeaderboard(Difficulty diff) {
    int d = static_cast<int>(diff);
    std::sort(profiles.begin(), profiles.end(), [d](const UserProfile& a, const UserProfile& b) {
        bool aHasBest = (a.bestTimeSec[d] >= 0.0);
        bool bHasBest = (b.bestTimeSec[d] >= 0.0);
        if (aHasBest != bHasBest) return aHasBest;
        if (aHasBest && std::abs(a.bestTimeSec[d] - b.bestTimeSec[d]) > 0.01) {
            return a.bestTimeSec[d] < b.bestTimeSec[d];
        }
        return a.wins[d] > b.wins[d];
    });
}

void GameUI::loadProfiles() {
    profiles.clear();
    std::string rawData;

#ifdef __EMSCRIPTEN__
    char* savedStr = (char*)EM_ASM_PTR({
        try {
            var data = window.localStorage.getItem('genius_square_profiles_v2');
            if (!data) return 0;
            var len = lengthBytesUTF8(data) + 1;
            var ptr = _malloc(len);
            stringToUTF8(data, ptr, len);
            return ptr;
        } catch (e) {
            return 0;
        }
    });
    if (savedStr != nullptr) {
        rawData = savedStr;
        free(savedStr);
    }
#else
    std::ifstream inFile("genius_profiles.dat");
    if (inFile.is_open()) {
        std::stringstream buffer;
        buffer << inFile.rdbuf();
        rawData = buffer.str();
    }
#endif

    if (!rawData.empty()) {
        std::istringstream stream(rawData);
        std::string line;
        if (std::getline(stream, line) && !line.empty()) {
            activeProfileName = line;
        }
        while (std::getline(stream, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            UserProfile p;
            if (iss >> p.name) {
                for (int d = 0; d < 5; ++d) {
                    if (!(iss >> p.wins[d] >> p.bestTimeSec[d])) {
                        p.wins[d] = 0;
                        p.bestTimeSec[d] = -1.0;
                    }
                }
                profiles.push_back(p);
            }
        }
    }

    if (profiles.empty()) {
        UserProfile def;
        def.name = "Player1";
        profiles.push_back(def);
        activeProfileName = "Player1";
        saveProfiles();
    } else {
        sortProfilesForLeaderboard(Difficulty::Beginner);
        bool foundActive = false;
        for (const auto& p : profiles) {
            if (p.name == activeProfileName) {
                foundActive = true;
                break;
            }
        }
        if (!foundActive) {
            activeProfileName = profiles[0].name;
        }
    }
}

void GameUI::saveProfiles() const {
    std::ostringstream oss;
    oss << activeProfileName << "\n";
    for (const auto& p : profiles) {
        oss << p.name;
        for (int d = 0; d < 5; ++d) {
            oss << " " << p.wins[d] << " " << p.bestTimeSec[d];
        }
        oss << "\n";
    }
    std::string serialized = oss.str();

#ifdef __EMSCRIPTEN__
    EM_ASM({
        try {
            var str = UTF8ToString($0);
            window.localStorage.setItem('genius_square_profiles_v2', str);
        } catch (e) {}
    }, serialized.c_str());
#else
    std::ofstream outFile("genius_profiles.dat");
    if (outFile.is_open()) {
        outFile << serialized;
    }
#endif
}

void GameUI::switchProfile(int index, Board& board) {
    if (index < 0 || index >= static_cast<int>(profiles.size())) return;
    activeProfileName = profiles[index].name;
    saveProfiles();

    if (netManager.isConnected()) {
        netManager.sendPlayerInfo();
    }

    board.rollDiceAndPlaceBlockers();
    undoStack.clear();
    heldPieceId = -1;
    isClickHoldMode = false;
    solvedByAutoSolver = false;
    solverStatusTimer = 0.0f;
    elapsedTime = 0.0;
    timerRunning = true;
    winSoundPlayed = false;
    blockerAnimTimer = 0.35f;
    confetti.clear();
    PlaySound(sfxPlace);
}

void GameUI::createOrSelectProfile(const std::string& rawName, Board& board) {
    std::string cleanName;
    for (unsigned char ch : rawName) {
        if (ch == ' ') cleanName.push_back('_');
        else if (ch >= 33) cleanName.push_back(static_cast<char>(ch));
    }
    if (cleanName.empty()) return;

    // Remove auto-generated default "Player1" if it has 0 wins across all levels
    if (profiles.size() == 1 && profiles[0].name == "Player1" && cleanName != "Player1") {
        bool hasAnyWin = false;
        for (int w : profiles[0].wins) {
            if (w > 0) hasAnyWin = true;
        }
        if (!hasAnyWin) {
            profiles.clear();
        }
    }

    for (int i = 0; i < static_cast<int>(profiles.size()); ++i) {
        if (profiles[i].name == cleanName) {
            switchProfile(i, board);
            return;
        }
    }

    UserProfile newProf;
    newProf.name = cleanName;
    profiles.push_back(newProf);
    sortProfilesForLeaderboard(board.getDifficulty());
    switchProfile(getActiveProfileIndex(), board);
}

// --- Undo History Stack ---

void GameUI::pushUndoSnapshot(const Board& board) {
    BoardSnapshot snap;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            snap.grid[r][c] = board.getCell(r, c);
        }
    }
    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        snap.placedPieces[id] = board.isPiecePlaced(id);
        snap.pieceShapes[id] = board.getPiece(id).getCells();
    }
    undoStack.push_back(snap);
}

void GameUI::performUndo(Board& board) {
    if (undoStack.empty()) {
        PlaySound(sfxInvalid);
        return;
    }

    BoardSnapshot snap = undoStack.back();
    undoStack.pop_back();

    std::vector<Point> blockers;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (snap.grid[r][c] == static_cast<int>(CellState::Blocker)) {
                blockers.push_back({ r, c });
            }
        }
    }
    board.setBlockers(blockers);

    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        Piece& piece = board.getPiece(id);
        bool matched = false;
        for (int flipPass = 0; flipPass < 2 && !matched; ++flipPass) {
            for (int rot = 0; rot < 4; ++rot) {
                if (piece.getCells() == snap.pieceShapes[id]) {
                    matched = true;
                    break;
                }
                piece.rotate90();
            }
            if (!matched) piece.flip();
        }

        if (snap.placedPieces[id]) {
            int minR = Board::SIZE, minC = Board::SIZE;
            for (int r = 0; r < Board::SIZE; ++r) {
                for (int c = 0; c < Board::SIZE; ++c) {
                    if (snap.grid[r][c] == id) {
                        minR = std::min(minR, r);
                        minC = std::min(minC, c);
                    }
                }
            }
            if (minR < Board::SIZE && minC < Board::SIZE) {
                board.placePiece(id, minR, minC);
            }
        }
    }

    heldPieceId = -1;
    isClickHoldMode = false;
    solvedByAutoSolver = false;
    if (netManager.isConnected()) {
        netManager.sendBoardUpdate(board);
    }
    PlaySound(sfxRotate);
}

// --- Bitboard Solver Actions ---

bool GameUI::applySolvedPieceToBoard(Board& board, const SolvedPiecePlacement& placement) {
    if (placement.boardCells.empty()) return false;

    int minR = Board::SIZE, minC = Board::SIZE;
    for (const auto& cell : placement.boardCells) {
        minR = std::min(minR, cell.r);
        minC = std::min(minC, cell.c);
    }

    std::vector<Point> targetRelCells;
    targetRelCells.reserve(placement.boardCells.size());
    for (const auto& cell : placement.boardCells) {
        targetRelCells.push_back({ cell.r - minR, cell.c - minC });
    }
    std::sort(targetRelCells.begin(), targetRelCells.end());

    Piece& piece = board.getPiece(placement.pieceId);
    bool matched = false;
    for (int flipPass = 0; flipPass < 2 && !matched; ++flipPass) {
        for (int rot = 0; rot < 4; ++rot) {
            std::vector<Point> curCells = piece.getCells();
            std::sort(curCells.begin(), curCells.end());
            if (curCells == targetRelCells) {
                matched = true;
                break;
            }
            piece.rotate90();
        }
        if (!matched) piece.flip();
    }

    if (!matched) return false;
    return board.placePiece(placement.pieceId, minR, minC);
}

void GameUI::triggerHint(Board& board) {
    if (board.isSolved()) return;

    heldPieceId = -1;
    isClickHoldMode = false;

    SolveResult res = solver.solve(board);
    bool isHeb = (currentLang == Language::Hebrew);

    if (!res.solved || res.placements.empty()) {
        shakeTimer = 0.18f;
        PlaySound(sfxInvalid);
        solverStatusMsg = isHeb
            ? "אין המשך חוקי ממצב זה — נסי לבטל מהלך [Z]"
            : "No valid solution from current state — try Undo [Z]";
        solverStatusTimer = 3.5f;
        return;
    }

    pushUndoSnapshot(board);
    const SolvedPiecePlacement& nextHint = res.placements.front();
    if (applySolvedPieceToBoard(board, nextHint)) {
        lastPlacedPieceId = nextHint.pieceId;
        placeFlashTimer = 0.35f;
        PlaySound(sfxPlace);

        char buf[96];
        if (isHeb) {
            std::snprintf(buf, sizeof(buf), "רמז הונח (חלק #%d | חושב ב-%.3f ms)", nextHint.pieceId, res.elapsedMs);
        } else {
            std::snprintf(buf, sizeof(buf), "Hint placed (Piece #%d | solved in %.3f ms)", nextHint.pieceId, res.elapsedMs);
        }
        solverStatusMsg = buf;
        solverStatusTimer = 3.5f;
    } else {
        undoStack.pop_back();
        PlaySound(sfxInvalid);
    }
}

void GameUI::triggerAutoSolve(Board& board) {
    if (board.isSolved()) return;

    heldPieceId = -1;
    isClickHoldMode = false;

    SolveResult res = solver.solve(board);
    bool isHeb = (currentLang == Language::Hebrew);

    if (!res.solved) {
        shakeTimer = 0.18f;
        PlaySound(sfxInvalid);
        solverStatusMsg = isHeb
            ? "לא קיים פתרון ממצב הלוח הנוכחי — לחצי איפוס [C]"
            : "Current placements block all solutions — press Reset [C]";
        solverStatusTimer = 3.5f;
        return;
    }

    pushUndoSnapshot(board);
    for (const auto& placement : res.placements) {
        applySolvedPieceToBoard(board, placement);
    }

    solvedByAutoSolver = true;
    timerRunning = false;
    winSoundPlayed = true;
    PlaySound(sfxWin);

    char buf[96];
    if (isHeb) {
        std::snprintf(buf, sizeof(buf), "הלוח נפתר אוטומטית תוך %.3f ms (Bitboard Solver)", res.elapsedMs);
    } else {
        std::snprintf(buf, sizeof(buf), "Auto-solved in %.3f ms (Bitboard Solver)", res.elapsedMs);
    }
    solverStatusMsg = buf;
    solverStatusTimer = 6.0f;
}

// --- Coordinate Scaling ---

float GameUI::getRenderScale() const {
    float scaleX = static_cast<float>(GetScreenWidth()) / VIRTUAL_WIDTH;
    float scaleY = static_cast<float>(GetScreenHeight()) / VIRTUAL_HEIGHT;
    return std::min(scaleX, scaleY);
}

Vector2 GameUI::getRenderOffset() const {
    float scale = getRenderScale();
    float offsetX = (GetScreenWidth() - VIRTUAL_WIDTH * scale) * 0.5f;
    float offsetY = (GetScreenHeight() - VIRTUAL_HEIGHT * scale) * 0.5f;
    return { offsetX, offsetY };
}

Vector2 GameUI::getVirtualMousePos() const {
    Vector2 rawMouse = GetMousePosition();
    float scale = getRenderScale();
    Vector2 offset = getRenderOffset();
    return {
        (rawMouse.x - offset.x) / scale,
        (rawMouse.y - offset.y) / scale
    };
}

void GameUI::spawnConfetti() {
    confetti.clear();
    float bx = getBoardOffsetX();
    float by = getBoardOffsetY();
    for (int i = 0; i < 95; ++i) {
        int colorIdx = GetRandomValue(1, Board::NUM_PIECES);
        confetti.push_back({
            { static_cast<float>(GetRandomValue(static_cast<int>(bx), static_cast<int>(bx + Board::SIZE * CELL_SIZE))),
              static_cast<float>(GetRandomValue(static_cast<int>(by - 40), static_cast<int>(by + 60))) },
            { static_cast<float>(GetRandomValue(-120, 120)),
              static_cast<float>(GetRandomValue(-220, -60)) },
            pieceColors[colorIdx],
            static_cast<float>(GetRandomValue(6, 11)),
            static_cast<float>(GetRandomValue(0, 360))
        });
    }
}

void GameUI::updateConfetti(float dt) {
    for (auto& p : confetti) {
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.vel.y += 420.0f * dt;
        p.rotation += 180.0f * dt;
    }
}

void GameUI::resetCurrentBoardPieces(Board& board) {
    bool anyPlaced = false;
    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        if (board.isPiecePlaced(id)) anyPlaced = true;
    }
    if (anyPlaced) {
        pushUndoSnapshot(board);
    }

    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        board.removePiece(id);
    }
    heldPieceId = -1;
    isClickHoldMode = false;
    solvedByAutoSolver = false;
    solverStatusTimer = 0.0f;
    winSoundPlayed = false;
    confetti.clear();
    if (netManager.isConnected()) {
        netManager.sendBoardUpdate(board);
    }
    PlaySound(sfxInvalid);
}

int GameUI::getTrayPieceAt(Vector2 virtualMouse, const Board& board) const {
    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        if (board.isPiecePlaced(id)) continue;

        const Piece& piece = board.getPiece(id);
        Vector2 basePos = getTrayPieceBasePos(id);

        for (const auto& cell : piece.getCells()) {
            Rectangle cellRect = {
                basePos.x + cell.c * TRAY_CELL_SIZE - 3.0f,
                basePos.y + cell.r * TRAY_CELL_SIZE - 3.0f,
                static_cast<float>(TRAY_CELL_SIZE) + 6.0f,
                static_cast<float>(TRAY_CELL_SIZE) + 6.0f
            };
            if (CheckCollisionPointRec(virtualMouse, cellRect)) {
                return id;
            }
        }
    }
    return -1;
}

Point GameUI::screenToBoardCell(Vector2 topLeftVirtual) const {
    int col = static_cast<int>(std::round((topLeftVirtual.x - getBoardOffsetX()) / CELL_SIZE));
    int row = static_cast<int>(std::round((topLeftVirtual.y - getBoardOffsetY()) / CELL_SIZE));
    return { row, col };
}

void GameUI::attemptPlaceHeldPiece(Board& board, Vector2 virtualMouse) {
    if (heldPieceId == -1) return;

    Vector2 topLeft = { virtualMouse.x - dragOffset.x, virtualMouse.y - dragOffset.y };
    Point target = screenToBoardCell(topLeft);

    pushUndoSnapshot(board);
    PlacementError err = board.checkPlacementError(heldPieceId, target.r, target.c);

    if (err == PlacementError::None && board.placePiece(heldPieceId, target.r, target.c)) {
        PlaySound(sfxPlace);
        lastPlacedPieceId = heldPieceId;
        placeFlashTimer = 0.28f;
        heldPieceId = -1;
        isClickHoldMode = false;
        if (netManager.isConnected()) {
            netManager.sendBoardUpdate(board);
        }
    } else {
        undoStack.pop_back();
        bool outsideBoard = (target.r < -1 || target.r > Board::SIZE || target.c < -1 || target.c > Board::SIZE);
        if (!outsideBoard) {
            shakeTimer = 0.18f;
            bool isHeb = (currentLang == Language::Hebrew);
            if (err == PlacementError::AdjacencyRuleViolated) {
                solverStatusMsg = isHeb
                    ? "אסור! בשלב זה חלקים מיוחדים אינם יכולים לגעת זה בזה בצלע"
                    : "Invalid! Special pieces cannot touch orthogonally in this level";
            } else if (err == PlacementError::CellOccupied) {
                solverStatusMsg = isHeb
                    ? "אסור! המשבצת כבר תפוסה על ידי חסם או חלק אחר"
                    : "Invalid! Cell is already occupied by a blocker or piece";
            } else if (err == PlacementError::OutOfBounds) {
                solverStatusMsg = isHeb
                    ? "אסור! החלק חורג מגבולות הלוח"
                    : "Invalid! Piece goes outside board boundaries";
            }
            solverStatusTimer = 3.2f;
        }
        PlaySound(sfxInvalid);
        heldPieceId = -1;
        isClickHoldMode = false;
        if (netManager.isConnected()) {
            netManager.sendBoardUpdate(board);
        }
    }
}

// --- Multiplayer Room Synchronization (Host clicks "Start Game" to begin simultaneously) ---

void GameUI::startMultiplayerMatchAsHost(Board& board) {
    if (!netManager.isConnected() || netManager.getRole() != NetRole::Host) return;

    board.rollDiceAndPlaceBlockers();
    undoStack.clear();
    heldPieceId = -1;
    isClickHoldMode = false;
    solvedByAutoSolver = false;
    solverStatusTimer = 0.0f;
    elapsedTime = 0.0;
    timerRunning = true;
    winSoundPlayed = false;
    blockerAnimTimer = 0.35f;
    confetti.clear();

    matchStarted = true;
    matchOutcome = 0;
    isMultiplayerModalOpen = false;

    netManager.resetMatchFlags();
    netManager.sendStartMatch(board);
    netManager.sendBoardUpdate(board);
    PlaySound(sfxPlace);
}

void GameUI::syncMultiplayerState(Board& board) {
    if (!netManager.isConnected()) return;

    // 1. Check if Host started a new match (received blocker coordinates)
    std::vector<Point> incomingBlockers;
    if (netManager.consumeMatchStart(incomingBlockers)) {
        board.setBlockers(incomingBlockers);
        undoStack.clear();
        heldPieceId = -1;
        isClickHoldMode = false;
        solvedByAutoSolver = false;
        solverStatusTimer = 0.0f;
        elapsedTime = 0.0;
        timerRunning = true;
        winSoundPlayed = false;
        blockerAnimTimer = 0.35f;
        confetti.clear();

        matchStarted = true;
        matchOutcome = 0;
        isMultiplayerModalOpen = false;

        netManager.sendBoardUpdate(board);
        PlaySound(sfxPlace);
    }

    // 2. Check if opponent finished the board first
    double oppWinTime = 0.0;
    if (matchStarted && matchOutcome == 0 && netManager.hasOpponentWon(oppWinTime)) {
        opponentFinalTime = oppWinTime;
        matchOutcome = 2; // Opponent won first
        timerRunning = false;
        PlaySound(sfxInvalid);
    }
}

void GameUI::updateMultiplayerModal(Board& board, Vector2 virtualMouse) {
    Rectangle modalBox = { 330.0f, 120.0f, 480.0f, 425.0f };
    Rectangle closeBtn = { modalBox.x + modalBox.width - 44.0f, modalBox.y + 14.0f, 32.0f, 32.0f };
    Rectangle createBtn = { modalBox.x + 30.0f, modalBox.y + 92.0f, modalBox.width - 60.0f, 44.0f };
    Rectangle startGameBtn = { modalBox.x + 30.0f, modalBox.y + 195.0f, modalBox.width - 60.0f, 48.0f };
    Rectangle codeInputBox = { modalBox.x + 30.0f, modalBox.y + 215.0f, 250.0f, 44.0f };
    Rectangle joinBtn = { modalBox.x + 292.0f, modalBox.y + 215.0f, 158.0f, 44.0f };
    Rectangle leaveRoomBtn = { modalBox.x + 30.0f, modalBox.y + modalBox.height - 56.0f, modalBox.width - 60.0f, 40.0f };

    bool isInRoom = (netManager.getState() != NetState::Disconnected);
    bool hostReadyToStart = (netManager.isConnected() && netManager.getRole() == NetRole::Host);

    bool overClickable = CheckCollisionPointRec(virtualMouse, closeBtn) ||
                         (!isInRoom && (CheckCollisionPointRec(virtualMouse, createBtn) ||
                                        (joinCodeInput.size() == 4 && CheckCollisionPointRec(virtualMouse, joinBtn)))) ||
                         (hostReadyToStart && CheckCollisionPointRec(virtualMouse, startGameBtn)) ||
                         (isInRoom && CheckCollisionPointRec(virtualMouse, leaveRoomBtn));

    if (!isInRoom && CheckCollisionPointRec(virtualMouse, codeInputBox)) {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
    } else if (overClickable) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        isMultiplayerModalOpen = false;
        PlaySound(sfxInvalid);
        return;
    }

    // Only allow typing a room code when not already inside a room
    if (!isInRoom) {
        int ch = GetCharPressed();
        while (ch > 0) {
            if (joinCodeInput.size() < 4) {
                if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) {
                    char upper = (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 'a' + 'A') : static_cast<char>(ch);
                    joinCodeInput.push_back(upper);
                }
            }
            ch = GetCharPressed();
        }

        if (IsKeyPressed(KEY_BACKSPACE) && !joinCodeInput.empty()) {
            joinCodeInput.pop_back();
        }

        if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && joinCodeInput.size() == 4) {
            matchStarted = false;
            matchOutcome = 0;
            timerRunning = false;
            netManager.joinRoom(joinCodeInput, activeProfileName);
            PlaySound(sfxRotate);
            return;
        }
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(virtualMouse, closeBtn) || !CheckCollisionPointRec(virtualMouse, modalBox)) {
            isMultiplayerModalOpen = false;
            return;
        }

        // Leave Room button (available whenever inside a room, before or during a match)
        if (isInRoom && CheckCollisionPointRec(virtualMouse, leaveRoomBtn)) {
            netManager.disconnect();
            joinCodeInput.clear();
            matchStarted = false;
            matchOutcome = 0;
            timerRunning = true;
            PlaySound(sfxInvalid);
            return;
        }

        if (!isInRoom) {
            if (CheckCollisionPointRec(virtualMouse, createBtn)) {
                matchStarted = false;
                matchOutcome = 0;
                timerRunning = false;
                joinCodeInput.clear();
                netManager.createRoom(activeProfileName);
                PlaySound(sfxRotate);
                return;
            }

            if (CheckCollisionPointRec(virtualMouse, joinBtn) && joinCodeInput.size() == 4) {
                matchStarted = false;
                matchOutcome = 0;
                timerRunning = false;
                netManager.joinRoom(joinCodeInput, activeProfileName);
                PlaySound(sfxRotate);
                return;
            }
        } else if (hostReadyToStart && CheckCollisionPointRec(virtualMouse, startGameBtn)) {
            startMultiplayerMatchAsHost(board);
            return;
        }
    }
}

void GameUI::drawMultiplayerModal(Vector2 virtualMouse) const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    bool isHeb = (currentLang == Language::Hebrew);
    bool isInRoom = (netManager.getState() != NetState::Disconnected);

    DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(BLACK, 0.62f));

    Rectangle modalBox = { 330.0f, 120.0f, 480.0f, 425.0f };
    Color panelBg = isWood ? Color{ 246, 241, 231, 255 } : Color{ 30, 41, 59, 255 };
    Color textCol = isWood ? Color{ 62, 39, 35, 255 } : Color{ 248, 250, 252, 255 };
    Color subCol = isWood ? Color{ 121, 85, 72, 255 } : Color{ 148, 163, 184, 255 };

    DrawRectangleRounded({ modalBox.x + 6, modalBox.y + 8, modalBox.width, modalBox.height }, 0.06f, 4, Fade(BLACK, 0.45f));
    DrawRectangleRounded(modalBox, 0.06f, 4, panelBg);
    DrawRectangleRoundedLinesEx(modalBox, 0.06f, 4, 2.0f, isWood ? Color{ 166, 134, 98, 255 } : Color{ 71, 85, 105, 255 });

    drawTextSmooth(isHeb ? "תחרות אונליין ראש-בראש (Multiplayer)" : "LIVE ONLINE MULTIPLAYER",
                   modalBox.x + 28.0f, modalBox.y + 20.0f, 20, textCol);

    Rectangle closeBtn = { modalBox.x + modalBox.width - 44.0f, modalBox.y + 14.0f, 32.0f, 32.0f };
    drawButtonCentered(closeBtn, "X", 16.0f, Color{ 220, 38, 38, 255 }, WHITE);

    if (!isInRoom) {
        // --- Lobby View: Choose either Create Room (Host) OR Join Room (Client) ---
        drawTextSmooth(isHeb ? "צרי חדר חדש וקבלי קוד בן 4 תווים, או הצטרפי לחדר קיים:" : "Create a 4-char room code or join an existing room:",
                       modalBox.x + 28.0f, modalBox.y + 52.0f, 13.5f, subCol);

        Rectangle createBtn = { modalBox.x + 30.0f, modalBox.y + 92.0f, modalBox.width - 60.0f, 44.0f };
        bool createHover = CheckCollisionPointRec(virtualMouse, createBtn);
        drawButtonCentered(createBtn,
                           isHeb ? "+ צור חדר חדש (מארח)" : "+ Create New Room (Host)",
                           16.0f,
                           createHover ? Color{ 13, 148, 136, 255 } : Color{ 15, 118, 110, 255 },
                           WHITE);

        drawTextSmooth(isHeb ? "או הקלידי קוד חדר בן 4 תווים להצטרפות:" : "Or enter 4-character room code to join:",
                       modalBox.x + 30.0f, modalBox.y + 186.0f, 14.5f, subCol);

        Rectangle codeInputBox = { modalBox.x + 30.0f, modalBox.y + 215.0f, 250.0f, 44.0f };
        DrawRectangleRounded(codeInputBox, 0.22f, 4, isWood ? WHITE : Color{ 15, 23, 42, 255 });
        DrawRectangleRoundedLinesEx(codeInputBox, 0.22f, 4, 2.0f, isWood ? Color{ 37, 99, 235, 255 } : Color{ 56, 189, 248, 255 });

        bool showCaret = (static_cast<int>(GetTime() * 2.0) % 2 == 0);
        std::string displayCode = joinCodeInput.empty()
            ? (showCaret ? "|" : "ABCD")
            : (joinCodeInput + (showCaret && joinCodeInput.size() < 4 ? "|" : ""));
        drawTextSmooth(displayCode, codeInputBox.x + 16.0f, codeInputBox.y + 12.0f, 18.0f,
                       joinCodeInput.empty() ? subCol : textCol);

        Rectangle joinBtn = { modalBox.x + 292.0f, modalBox.y + 215.0f, 158.0f, 44.0f };
        bool canJoin = (joinCodeInput.size() == 4);
        drawButtonCentered(joinBtn,
                           isHeb ? "הצטרף לחדר" : "Join Room",
                           15.5f,
                           canJoin ? Color{ 37, 99, 235, 255 } : (isWood ? Color{ 185, 170, 150, 255 } : Color{ 51, 65, 85, 255 }),
                           WHITE);

        if (!netManager.getLastError().empty()) {
            drawTextSmooth(netManager.getLastError(), modalBox.x + 30.0f, modalBox.y + 280.0f, 14.5f, Color{ 220, 38, 38, 255 });
        }
    } else {
        // --- Active Room View: Locked to either Host or Client role ---
        bool isHost = (netManager.getRole() == NetRole::Host);
        std::string roleHeader = isHeb
            ? (isHost ? "את המארחת (Host) של החדר" : "הצטרפת לחדר כאורחת (Guest)")
            : (isHost ? "You are the Room Host" : "You joined as Guest");
        drawTextSmooth(roleHeader, modalBox.x + 28.0f, modalBox.y + 54.0f, 15.0f, subCol);

        // Highlighted Room Code Card
        Rectangle codeCard = { modalBox.x + 30.0f, modalBox.y + 92.0f, modalBox.width - 60.0f, 76.0f };
        DrawRectangleRounded(codeCard, 0.2f, 4, isWood ? Color{ 232, 221, 203, 255 } : Color{ 15, 23, 42, 255 });
        DrawRectangleRoundedLinesEx(codeCard, 0.2f, 4, 1.8f, isWood ? Color{ 184, 156, 122, 255 } : Color{ 56, 189, 248, 255 });

        std::string codeDisplay = netManager.getRoomCode().empty() ? "..." : netManager.getRoomCode();
        std::string codeTitle = isHeb ? ("קוד חדר: " + codeDisplay) : ("Room Code: " + codeDisplay);
        drawTextSmooth(codeTitle, codeCard.x + 24.0f, codeCard.y + 24.0f, 24.0f, textCol);

        if (netManager.getState() == NetState::Connecting) {
            drawTextSmooth(isHeb ? "מתחבר לשרת..." : "Connecting to server...",
                           modalBox.x + 30.0f, modalBox.y + 195.0f, 16.0f, subCol);
        } else if (netManager.getState() == NetState::WaitingForOpponent) {
            drawTextSmooth(isHeb ? "ממתין ליריב שיצטרף עם הקוד שלמעלה..." : "Waiting for opponent to join with the code above...",
                           modalBox.x + 30.0f, modalBox.y + 195.0f, 15.5f,
                           isWood ? Color{ 180, 83, 9, 255 } : Color{ 250, 204, 21, 255 });
        } else if (netManager.isConnected()) {
            if (isHost) {
                Rectangle startGameBtn = { modalBox.x + 30.0f, modalBox.y + 195.0f, modalBox.width - 60.0f, 48.0f };
                bool startHover = CheckCollisionPointRec(virtualMouse, startGameBtn);
                drawButtonCentered(startGameBtn,
                                   isHeb ? "התחל משחק (Start Game)" : "Start Game",
                                   17.5f,
                                   startHover ? Color{ 22, 163, 74, 255 } : Color{ 21, 128, 61, 255 },
                                   WHITE);

                std::string readySub = isHeb
                    ? ("היריב (" + netManager.getOpponentName() + ") מוכן בחדר!")
                    : ("Opponent (" + netManager.getOpponentName() + ") is ready!");
                drawTextSmooth(readySub, modalBox.x + 30.0f, modalBox.y + 258.0f, 15.0f,
                               isWood ? Color{ 21, 128, 61, 255 } : Color{ 52, 211, 153, 255 });
            } else {
                std::string waitMsg = matchStarted
                    ? (isHeb ? "המשחק פעיל! סגרי חלון זה (X) כדי להמשיך לשחק." : "Match in progress! Close (X) to play.")
                    : (isHeb ? "מחובר! ממתין למארח שילחץ 'התחל משחק'..." : "Connected! Waiting for Host to press Start Game...");
                drawTextSmooth(waitMsg, modalBox.x + 30.0f, modalBox.y + 205.0f, 15.5f,
                               isWood ? Color{ 21, 128, 61, 255 } : Color{ 52, 211, 153, 255 });
            }
        }

        // Leave Room button (always visible when inside a room)
        Rectangle leaveRoomBtn = { modalBox.x + 30.0f, modalBox.y + modalBox.height - 56.0f, modalBox.width - 60.0f, 40.0f };
        bool leaveHover = CheckCollisionPointRec(virtualMouse, leaveRoomBtn);
        drawButtonCentered(leaveRoomBtn,
                           isHeb ? "צא מהחדר (Leave Room)" : "Leave Room",
                           15.5f,
                           leaveHover ? Color{ 220, 38, 38, 255 } : Color{ 185, 28, 28, 255 },
                           WHITE);
    }
}
void GameUI::updateProfileModal(Board& board, Vector2 virtualMouse) {
    Rectangle modalBox = { 320.0f, 110.0f, 500.0f, 445.0f };
    Rectangle modalLangBtn = { modalBox.x + modalBox.width - 122.0f, modalBox.y + 14.0f, 68.0f, 32.0f };
    Rectangle closeBtn = { modalBox.x + modalBox.width - 44.0f, modalBox.y + 14.0f, 32.0f, 32.0f };
    Rectangle inputBox = { modalBox.x + 25.0f, modalBox.y + modalBox.height - 62.0f, 310.0f, 38.0f };
    Rectangle addBtn = { modalBox.x + 345.0f, modalBox.y + modalBox.height - 62.0f, 130.0f, 38.0f };

bool onlyDefaultAutoPlayer = (profiles.size() == 1 && profiles[0].name == "Player1" &&
                                  profiles[0].wins == std::array<int, 5>{ 0, 0, 0, 0, 0 });
    bool overClickable = (!onlyDefaultAutoPlayer && CheckCollisionPointRec(virtualMouse, closeBtn)) ||
                         CheckCollisionPointRec(virtualMouse, modalLangBtn) ||
                         CheckCollisionPointRec(virtualMouse, addBtn);
    int maxVisible = std::min(5, static_cast<int>(profiles.size()));
    for (int i = 0; i < maxVisible; ++i) {
        Rectangle rowRect = { modalBox.x + 25.0f, modalBox.y + 92.0f + i * 48.0f, modalBox.width - 50.0f, 40.0f };
        if (CheckCollisionPointRec(virtualMouse, rowRect)) overClickable = true;
    }

    if (CheckCollisionPointRec(virtualMouse, inputBox)) {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
    } else if (overClickable) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    if (IsKeyPressed(KEY_ESCAPE) && !onlyDefaultAutoPlayer) {
        isProfileModalOpen = false;
        isStartupScreen = false;
        newProfileInput.clear();
        PlaySound(sfxInvalid);
        return;
    }

    bool receivedChar = false;
    int ch = GetCharPressed();
    while (ch > 0) {
        if (countUtf8Chars(newProfileInput) < 14) {
            if (ch >= 32 && ch <= 125) {
                newProfileInput.push_back(static_cast<char>(ch));
                receivedChar = true;
            } else if (ch >= 0x05D0 && ch <= 0x05EA) {
                unsigned char b0 = static_cast<unsigned char>(0xC0 | (ch >> 6));
                unsigned char b1 = static_cast<unsigned char>(0x80 | (ch & 0x3F));
                newProfileInput.push_back(static_cast<char>(b0));
                newProfileInput.push_back(static_cast<char>(b1));
                receivedChar = true;
            }
        }
        ch = GetCharPressed();
    }

    if (!receivedChar && countUtf8Chars(newProfileInput) < 14) {
        if (currentLang == Language::Hebrew) {
            int keysToCheck[] = {
                KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P,
                KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON,
                KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M, KEY_COMMA, KEY_PERIOD
            };
            for (int k : keysToCheck) {
                if (IsKeyPressed(k)) {
                    std::string hebChar = mapKeyToHebrewUtf8(k);
                    if (!hebChar.empty()) newProfileInput += hebChar;
                }
            }
        } else {
            bool shiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            for (int k = KEY_A; k <= KEY_Z; ++k) {
                if (IsKeyPressed(k)) {
                    char letter = static_cast<char>((shiftDown ? 'A' : 'a') + (k - KEY_A));
                    newProfileInput.push_back(letter);
                }
            }
        }

        for (int k = KEY_ZERO; k <= KEY_NINE; ++k) {
            if (IsKeyPressed(k)) {
                char digit = static_cast<char>('0' + (k - KEY_ZERO));
                newProfileInput.push_back(digit);
            }
        }
        if (IsKeyPressed(KEY_SPACE) && !newProfileInput.empty()) {
            newProfileInput.push_back('_');
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE) && !newProfileInput.empty()) {
        popLastUtf8Char(newProfileInput);
    }

    if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && !newProfileInput.empty()) {
        createOrSelectProfile(newProfileInput, board);
        newProfileInput.clear();
        isProfileModalOpen = false;
        isStartupScreen = false;
        return;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(virtualMouse, modalLangBtn)) {
            currentLang = (currentLang == Language::Hebrew) ? Language::English : Language::Hebrew;
            updateControlRects();
            PlaySound(sfxRotate);
            return;
        }

        if ((!isStartupScreen && !CheckCollisionPointRec(virtualMouse, modalBox)) ||
            (!onlyDefaultAutoPlayer && CheckCollisionPointRec(virtualMouse, closeBtn))) {
            if (isStartupScreen) {
                switchProfile(getActiveProfileIndex(), board);
            }
            isProfileModalOpen = false;
            isStartupScreen = false;
            newProfileInput.clear();
            return;
        }

        if (CheckCollisionPointRec(virtualMouse, addBtn) && !newProfileInput.empty()) {
            createOrSelectProfile(newProfileInput, board);
            newProfileInput.clear();
            isProfileModalOpen = false;
            isStartupScreen = false;
            return;
        }

        for (int i = 0; i < maxVisible; ++i) {
            Rectangle rowRect = { modalBox.x + 25.0f, modalBox.y + 92.0f + i * 48.0f, modalBox.width - 50.0f, 40.0f };
            if (CheckCollisionPointRec(virtualMouse, rowRect)) {
                switchProfile(i, board);
                isProfileModalOpen = false;
                isStartupScreen = false;
                return;
            }
        }
    }
}

void GameUI::update(Board& board) {
    float dt = GetFrameTime();
    Vector2 virtualMouse = getVirtualMousePos();

    // Quit Game button check (always responsive, even if modal is open)
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, quitButton)) {
        saveProfiles();
        shouldExitGame = true;
        return;
    }

    if (isProfileModalOpen) {
        updateProfileModal(board, virtualMouse);
        return;
    }

    if (isMultiplayerModalOpen) {
        updateMultiplayerModal(board, virtualMouse);
        syncMultiplayerState(board);
        return;
    }

    syncMultiplayerState(board);

    if (shakeTimer > 0.0f) shakeTimer = std::max(0.0f, shakeTimer - dt);
    if (blockerAnimTimer > 0.0f) blockerAnimTimer = std::max(0.0f, blockerAnimTimer - dt);
    if (placeFlashTimer > 0.0f) placeFlashTimer = std::max(0.0f, placeFlashTimer - dt);
    if (solverStatusTimer > 0.0f) solverStatusTimer = std::max(0.0f, solverStatusTimer - dt);

    int filledCells = 0;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (board.getCell(r, c) >= 1) filledCells++;
        }
    }
    float targetProgress = static_cast<float>(filledCells) / 29.0f;
    displayedProgress += (targetProgress - displayedProgress) * std::min(1.0f, dt * 14.0f);

    if (board.isSolved()) {
        timerRunning = false;
        if (!winSoundPlayed && !solvedByAutoSolver) {
            PlaySound(sfxWin);
            spawnConfetti();
            winSoundPlayed = true;

            if (netManager.isConnected() && matchStarted && matchOutcome == 0) {
                matchOutcome = 1;
                netManager.sendMatchWon(elapsedTime);
            }

            int idx = getActiveProfileIndex();
            int diffIdx = static_cast<int>(board.getDifficulty());
            profiles[idx].wins[diffIdx]++;
            if (profiles[idx].bestTimeSec[diffIdx] < 0.0 || elapsedTime < profiles[idx].bestTimeSec[diffIdx]) {
                profiles[idx].bestTimeSec[diffIdx] = elapsedTime;
            }
            sortProfilesForLeaderboard(board.getDifficulty());
            saveProfiles();
        }
        updateConfetti(dt);
    } else if (timerRunning) {
        elapsedTime += dt;
    }

    bool overButton = CheckCollisionPointRec(virtualMouse, profileButton) ||
                      CheckCollisionPointRec(virtualMouse, difficultyButton) ||
                      CheckCollisionPointRec(virtualMouse, onlineButton) ||
                      CheckCollisionPointRec(virtualMouse, langButton) ||
                      CheckCollisionPointRec(virtualMouse, themeButton) ||
                      CheckCollisionPointRec(virtualMouse, resetButton) ||
                      CheckCollisionPointRec(virtualMouse, newRollButton) ||
                      CheckCollisionPointRec(virtualMouse, quitButton) ||
                      (!board.isSolved() && (CheckCollisionPointRec(virtualMouse, hintButton) ||
                                             CheckCollisionPointRec(virtualMouse, solveButton))) ||
                      (!undoStack.empty() && CheckCollisionPointRec(virtualMouse, undoButton)) ||
                      (heldPieceId != -1 && (CheckCollisionPointRec(virtualMouse, rotateButton) ||
                                             CheckCollisionPointRec(virtualMouse, flipButton)));
    bool overPiece = (heldPieceId == -1 && getTrayPieceAt(virtualMouse, board) != -1);

    if (heldPieceId != -1) {
        SetMouseCursor(MOUSE_CURSOR_RESIZE_ALL);
    } else if (overButton || overPiece) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    // Open Player Profile / Leaderboard Selector [U]
    bool profileClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, profileButton);
    if (profileClicked || IsKeyPressed(KEY_U)) {
        sortProfilesForLeaderboard(board.getDifficulty());
        isProfileModalOpen = true;
        newProfileInput.clear();
        PlaySound(sfxRotate);
        return;
    }

    // Cycle Difficulty Level [D]
    bool diffClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, difficultyButton);
    if (diffClicked || IsKeyPressed(KEY_D)) {
        cycleDifficulty(board);
        return;
    }

    // Open Online Multiplayer Modal [M]
    bool onlineClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, onlineButton);
    if (onlineClicked || IsKeyPressed(KEY_M)) {
        isMultiplayerModalOpen = true;
        PlaySound(sfxRotate);
        return;
    }

    // Toggle Language (mirrors entire UI layout RTL/LTR) [L]
    bool langClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, langButton);
    if (langClicked || IsKeyPressed(KEY_L)) {
        currentLang = (currentLang == Language::Hebrew) ? Language::English : Language::Hebrew;
        updateControlRects();
        PlaySound(sfxRotate);
        return;
    }

    // Toggle Theme [T]
    bool themeClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, themeButton);
    if (themeClicked || IsKeyPressed(KEY_T)) {
        currentTheme = (currentTheme == ThemeMode::LightWood) ? ThemeMode::DarkSlate : ThemeMode::LightWood;
        PlaySound(sfxRotate);
        return;
    }

    // Hint [H]
    bool hintClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, hintButton);
    if (hintClicked || IsKeyPressed(KEY_H)) {
        triggerHint(board);
        if (netManager.isConnected()) netManager.sendBoardUpdate(board);
        return;
    }

    // Auto-Solve [S]
    bool solveClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, solveButton);
    if (solveClicked || IsKeyPressed(KEY_S)) {
        triggerAutoSolve(board);
        if (netManager.isConnected()) netManager.sendBoardUpdate(board);
        return;
    }

    // Undo Last Move [Z]
    bool undoClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, undoButton);
    if (undoClicked || IsKeyPressed(KEY_Z)) {
        performUndo(board);
        return;
    }

    // Reset Current Board Pieces [C]
    bool resetClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, resetButton);
    if (resetClicked || IsKeyPressed(KEY_C)) {
        resetCurrentBoardPieces(board);
        return;
    }

    // New Roll [SPACE]
    bool newRollClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, newRollButton);
    if (newRollClicked || IsKeyPressed(KEY_SPACE)) {
        if (netManager.isConnected()) {
            if (netManager.getRole() == NetRole::Host) {
                startMultiplayerMatchAsHost(board);
            } else {
                bool isHeb = (currentLang == Language::Hebrew);
                solverStatusMsg = isHeb
                    ? "רק המארח (Host) יכול להתחיל הגרלה חדשה בחדר"
                    : "Only the Room Host can start a new roll";
                solverStatusTimer = 3.0f;
                PlaySound(sfxInvalid);
            }
            return;
        }

        board.rollDiceAndPlaceBlockers();
        undoStack.clear();
        heldPieceId = -1;
        isClickHoldMode = false;
        solvedByAutoSolver = false;
        solverStatusTimer = 0.0f;
        elapsedTime = 0.0;
        timerRunning = true;
        winSoundPlayed = false;
        blockerAnimTimer = 0.35f;
        confetti.clear();
        PlaySound(sfxRotate);
        return;
    }

    // Rotate [R] & Flip [F]
    if (heldPieceId != -1) {
        bool rotBtnClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, rotateButton);
        if (rotBtnClicked || IsKeyPressed(KEY_R)) {
            board.getPiece(heldPieceId).rotate90();
            PlaySound(sfxRotate);
            if (rotBtnClicked) return;
        }

        bool flipBtnClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtualMouse, flipButton);
        if (flipBtnClicked || IsKeyPressed(KEY_F)) {
            board.getPiece(heldPieceId).flip();
            PlaySound(sfxRotate);
            if (flipBtnClicked) return;
        }

        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
            heldPieceId = -1;
            isClickHoldMode = false;
            PlaySound(sfxInvalid);
            return;
        }
    }

    // Hybrid Click-to-Pick/Click-to-Place AND Drag-and-Drop
    if (heldPieceId == -1) {
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            int trayId = getTrayPieceAt(virtualMouse, board);
            if (trayId != -1) {
                heldPieceId = trayId;
                dragOffset = { CELL_SIZE * 0.5f, CELL_SIZE * 0.5f };
                pickupMousePos = virtualMouse;
                isClickHoldMode = false;
                PlaySound(sfxRotate);
            } else {
                float bx = getBoardOffsetX();
                float by = getBoardOffsetY();
                int boardCol = static_cast<int>(std::floor((virtualMouse.x - bx) / CELL_SIZE));
                int boardRow = static_cast<int>(std::floor((virtualMouse.y - by) / CELL_SIZE));

                if (boardRow >= 0 && boardRow < Board::SIZE && boardCol >= 0 && boardCol < Board::SIZE) {
                    int cellVal = board.getCell(boardRow, boardCol);
                    if (cellVal >= 1 && cellVal <= Board::NUM_PIECES) {
                        pushUndoSnapshot(board);
                        board.removePiece(cellVal);
                        if (netManager.isConnected()) {
                            netManager.sendBoardUpdate(board);
                        }
                        heldPieceId = cellVal;
                        dragOffset = { CELL_SIZE * 0.5f, CELL_SIZE * 0.5f };
                        pickupMousePos = virtualMouse;
                        isClickHoldMode = false;
                        PlaySound(sfxRotate);
                    }
                }
            }
        }
    } else {
        if (!isClickHoldMode) {
            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                float dx = virtualMouse.x - pickupMousePos.x;
                float dy = virtualMouse.y - pickupMousePos.y;
                float moveDist = std::sqrt(dx * dx + dy * dy);

                if (moveDist < 8.0f) {
                    isClickHoldMode = true;
                } else {
                    attemptPlaceHeldPiece(board, virtualMouse);
                }
            }
        } else {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                int otherTrayId = getTrayPieceAt(virtualMouse, board);
                if (otherTrayId != -1) {
                    heldPieceId = otherTrayId;
                    PlaySound(sfxRotate);
                } else {
                    attemptPlaceHeldPiece(board, virtualMouse);
                }
            }
        }
    }
}

void GameUI::drawStyledBlock(float x, float y, float size, Color baseColor, bool elevated,
                             float flashAlpha, bool isRestricted) const {
    float pad = 2.5f;
    Rectangle rect = { x + pad, y + pad, size - pad * 2, size - pad * 2 };

    float shadowOffset = elevated ? 8.0f : 3.0f;
    Rectangle shadowRect = { rect.x + shadowOffset * 0.45f, rect.y + shadowOffset, rect.width, rect.height };
    Color shadowCol = (currentTheme == ThemeMode::LightWood) ? Color{ 62, 39, 35, 255 } : BLACK;
    DrawRectangleRounded(shadowRect, 0.22f, 4, Fade(shadowCol, elevated ? 0.38f : 0.24f));

    DrawRectangleRounded(rect, 0.22f, 4, baseColor);

    Rectangle innerHighlight = { rect.x + 3, rect.y + 3, rect.width - 6, rect.height * 0.34f };
    DrawRectangleRounded(innerHighlight, 0.3f, 4, Fade(WHITE, 0.26f));

    if (flashAlpha > 0.0f) {
        DrawRectangleRounded(rect, 0.22f, 4, Fade(WHITE, flashAlpha * 0.55f));
    }

    if (isRestricted) {
        // Distinctive golden double-border + inner diamond emblem for restricted pieces
        Color goldGlow = { 250, 204, 21, 255 };
        DrawRectangleRoundedLinesEx(rect, 0.22f, 4, 2.8f, goldGlow);

        Rectangle innerFrame = { rect.x + 4.5f, rect.y + 4.5f, rect.width - 9.0f, rect.height - 9.0f };
        DrawRectangleRoundedLinesEx(innerFrame, 0.18f, 4, 1.2f, Fade(WHITE, 0.78f));

        float cx = rect.x + rect.width * 0.5f;
        float cy = rect.y + rect.height * 0.5f;
        float r = size * 0.12f;
        DrawPoly({ cx, cy }, 4, r, 0.0f, Fade(goldGlow, 0.92f));
        DrawPolyLinesEx({ cx, cy }, 4, r, 0.0f, 1.3f, { 120, 53, 15, 230 });
    } else {
        Color borderCol = (currentTheme == ThemeMode::LightWood) ? Fade({ 45, 25, 15, 255 }, 0.25f) : Fade(WHITE, 0.22f);
        DrawRectangleRoundedLinesEx(rect, 0.22f, 4, 1.5f, borderCol);
    }
}

void GameUI::draw(const Board& board) const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    ClearBackground(isWood ? Color{ 246, 241, 231, 255 } : Color{ 15, 23, 42, 255 });

    Camera2D cam = { 0 };
    cam.offset = getRenderOffset();
    cam.target = { 0.0f, 0.0f };
    cam.rotation = 0.0f;
    cam.zoom = getRenderScale();

    BeginMode2D(cam);

    Vector2 shakeOffset = { 0.0f, 0.0f };
    if (shakeTimer > 0.0f) {
        shakeOffset.x = std::sin(shakeTimer * 75.0f) * 5.0f;
    }

    Vector2 virtualMouse = getVirtualMousePos();

    drawHeaderAndControls(board, virtualMouse);
    drawBoardGrid(board, shakeOffset);
    drawProgressBar(board);
    drawTrayPieces(board, virtualMouse);

    if (netManager.isConnected() && matchStarted) {
        drawOpponentMiniBoard();
    }

    if (!isProfileModalOpen && !isMultiplayerModalOpen) {
        drawHeldPieceAndGhost(board, virtualMouse);
    }

    for (const auto& p : confetti) {
        DrawRectanglePro({ p.pos.x, p.pos.y, p.size, p.size * 0.6f },
                         { p.size * 0.5f, p.size * 0.3f }, p.rotation, p.color);
    }

    if (board.isSolved() || matchOutcome == 2) {
        drawWinBanner();
    }

    if (isProfileModalOpen) {
        drawProfileModal(virtualMouse, board.getDifficulty());
    }

    if (isMultiplayerModalOpen) {
        drawMultiplayerModal(virtualMouse);
    }

    EndMode2D();
}

void GameUI::drawHeaderAndControls(const Board& board, Vector2 virtualMouse) const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    bool isHeb = (currentLang == Language::Hebrew);
    float panelX = getSidePanelX();
    float boardX = getBoardOffsetX();
    float boardRight = boardX + Board::SIZE * CELL_SIZE + 16.0f;

    Color titleColor = isWood ? Color{ 62, 39, 35, 255 } : Color{ 248, 250, 252, 255 };
    Color subColor = isWood ? Color{ 121, 85, 72, 255 } : Color{ 148, 163, 184, 255 };

    if (isHeb) {
        std::string titleKey = "הריבוע הגאוני";
        auto itT = visualTextCache.find(titleKey);
        if (itT == visualTextCache.end()) itT = visualTextCache.emplace(titleKey, prepareVisualText(titleKey)).first;
        Vector2 tSize = MeasureTextEx(uiFont, itT->second.c_str(), 22, 0.6f);
        DrawTextEx(uiFont, itT->second.c_str(), { boardRight - tSize.x, 22.0f }, 22, 0.6f, titleColor);

        std::string subKey = "קליק או גרירה להזזה | קליק על הלוח להנחה | ימני לביטול";
        auto itS = visualTextCache.find(subKey);
        if (itS == visualTextCache.end()) itS = visualTextCache.emplace(subKey, prepareVisualText(subKey)).first;
        Vector2 sSize = MeasureTextEx(uiFont, itS->second.c_str(), 14, 0.6f);
        DrawTextEx(uiFont, itS->second.c_str(), { boardRight - sSize.x, 56.0f }, 14, 0.6f, subColor);
    } else {
        drawTextSmooth("GENIUS SQUARE", boardX - 16.0f, 24.0f, 18, titleColor);
        drawTextSmooth("Click or Drag a piece | Click board to place | Right-Click to cancel",
                       boardX - 16.0f, 56.0f, 14, subColor);
    }

    // Status & error notification banner (shows invalid placement reason or solver status)
    if (solverStatusTimer > 0.0f && !solverStatusMsg.empty()) {
        Rectangle statusPill = { boardX - 16.0f, 80.0f, Board::SIZE * CELL_SIZE + 32.0f, 26.0f };
        bool isWarning = (solverStatusMsg.find("אסור") != std::string::npos ||
                          solverStatusMsg.find("Invalid") != std::string::npos ||
                          solverStatusMsg.find("אין") != std::string::npos ||
                          solverStatusMsg.find("No valid") != std::string::npos);

        Color pillBg = isWarning
            ? (isWood ? Color{ 254, 226, 226, 250 } : Color{ 69, 10, 10, 245 })
            : (isWood ? Color{ 232, 221, 203, 245 } : Color{ 30, 41, 59, 245 });
        Color pillText = isWarning
            ? (isWood ? Color{ 185, 28, 28, 255 } : Color{ 252, 165, 165, 255 })
            : (isWood ? Color{ 15, 118, 110, 255 } : Color{ 56, 189, 248, 255 });

        DrawRectangleRounded(statusPill, 0.35f, 4, pillBg);
        DrawRectangleRoundedLinesEx(statusPill, 0.35f, 4, 1.4f, pillText);

        auto itMsg = visualTextCache.find(solverStatusMsg);
        if (itMsg == visualTextCache.end()) {
            itMsg = visualTextCache.emplace(solverStatusMsg, prepareVisualText(solverStatusMsg)).first;
        }
        Vector2 mSize = MeasureTextEx(uiFont, itMsg->second.c_str(), 13.5f, 0.6f);
        DrawTextEx(uiFont, itMsg->second.c_str(),
                   { statusPill.x + (statusPill.width - mSize.x) * 0.5f, statusPill.y + (statusPill.height - mSize.y) * 0.5f },
                   13.5f, 0.6f, pillText);
    }

    // Active User Profile / Leaderboard Button
    const UserProfile& activeUser = profiles[getActiveProfileIndex()];
    bool profHovered = CheckCollisionPointRec(virtualMouse, profileButton);
    Color profBg = isWood
        ? (profHovered ? Color{ 218, 203, 180, 255 } : Color{ 232, 221, 203, 255 })
        : (profHovered ? Color{ 51, 65, 85, 255 } : Color{ 30, 41, 59, 255 });
    std::string profLabel = isHeb ? ("שחקן: " + activeUser.name) : ("Player: " + activeUser.name);
    drawButtonCentered(profileButton, profLabel, 13.5f, profBg, titleColor);
    DrawRectangleRoundedLinesEx(profileButton, 0.25f, 4, 1.5f, isWood ? Color{ 184, 156, 122, 255 } : Color{ 71, 85, 105, 255 });

    // Difficulty Level Selector Button [D]
    std::string diffLabel;
    Color diffCol = { 22, 163, 74, 255 };
    switch (board.getDifficulty()) {
        case Difficulty::Beginner:
            diffLabel = isHeb ? "שלב: מתחילים [D]" : "Level: Beginner [D]";
            diffCol = { 22, 163, 74, 255 };
            break;
        case Difficulty::Junior:
            diffLabel = isHeb ? "שלב: צעירים [D]" : "Level: Junior [D]";
            diffCol = { 14, 165, 233, 255 };
            break;
        case Difficulty::Advanced:
            diffLabel = isHeb ? "שלב: מתקדמים [D]" : "Level: Advanced [D]";
            diffCol = { 217, 119, 6, 255 };
            break;
        case Difficulty::Expert:
            diffLabel = isHeb ? "שלב: מומחים [D]" : "Level: Expert [D]";
            diffCol = { 220, 38, 38, 255 };
            break;
        case Difficulty::Champions:
            diffLabel = isHeb ? "שלב: אלופים [D]" : "Level: Champions [D]";
            diffCol = { 126, 34, 206, 255 };
            break;
    }
    drawButtonCentered(difficultyButton, diffLabel, 13.5f, diffCol, WHITE);

    // Online Multiplayer Button [M]
    bool onlineHovered = CheckCollisionPointRec(virtualMouse, onlineButton);
    Color onlineCol = netManager.isConnected()
        ? Color{ 22, 163, 74, 255 }
        : (onlineHovered ? Color{ 37, 99, 235, 255 } : Color{ 29, 78, 216, 255 });
    std::string onlineLabel = isHeb ? "אונליין [M]" : "Online [M]";
    drawButtonCentered(onlineButton, onlineLabel, 13.5f, onlineCol, WHITE);

    // Stats Pill Bar (Time | Wins | Best for current difficulty)
    int diffIdx = static_cast<int>(board.getDifficulty());
    int totalSeconds = static_cast<int>(elapsedTime);
    char currentStr[48];
    std::snprintf(currentStr, sizeof(currentStr), isHeb ? "זמן: %02d:%02d" : "Time: %02d:%02d",
                  totalSeconds / 60, totalSeconds % 60);

    char bestStr[48];
    if (activeUser.bestTimeSec[diffIdx] < 0.0) {
        std::snprintf(bestStr, sizeof(bestStr), isHeb ? "שיא: --:--" : "Best: --:--");
    } else {
        int bSec = static_cast<int>(activeUser.bestTimeSec[diffIdx]);
        std::snprintf(bestStr, sizeof(bestStr), isHeb ? "שיא: %02d:%02d" : "Best: %02d:%02d", bSec / 60, bSec % 60);
    }

    char winsStr[48];
    std::snprintf(winsStr, sizeof(winsStr), isHeb ? "ניצחונות: %d" : "Wins: %d", activeUser.wins[diffIdx]);

    Rectangle statsPill = { panelX, 72.0f, static_cast<float>(PANEL_W), 36.0f };
    DrawRectangleRounded(statsPill, 0.3f, 4, isWood ? Color{ 232, 221, 203, 255 } : Color{ 30, 41, 59, 255 });
    Color timeCol = board.isSolved() ? (isWood ? Color{ 21, 128, 61, 255 } : Color{ 52, 211, 153, 255 }) : titleColor;

    drawTextSmooth(currentStr, panelX + 18.0f,  81.0f, 17, timeCol);
    drawTextSmooth(winsStr,    panelX + 162.0f, 81.0f, 17, titleColor);
    drawTextSmooth(bestStr,    panelX + 305.0f, 81.0f, 17, isWood ? Color{ 180, 83, 9, 255 } : Color{ 250, 204, 21, 255 });

    // Top-Row Buttons: Language [L], Theme [T], Reset [C], New Roll, Quit
    bool langHovered = CheckCollisionPointRec(virtualMouse, langButton);
    Color langBg = isWood
        ? (langHovered ? Color{ 184, 156, 122, 255 } : Color{ 212, 185, 148, 255 })
        : (langHovered ? Color{ 71, 85, 105, 255 } : Color{ 51, 65, 85, 255 });
    drawButtonCentered(langButton, isHeb ? "EN [L]" : "עברית", 14.0f, langBg, titleColor);

    bool themeHovered = CheckCollisionPointRec(virtualMouse, themeButton);
    Color themeBtnCol = isWood
        ? (themeHovered ? Color{ 120, 85, 65, 255 } : Color{ 93, 64, 55, 255 })
        : (themeHovered ? Color{ 71, 85, 105, 255 } : Color{ 51, 65, 85, 255 });
    std::string themeLabel = isHeb
        ? (isWood ? "מצב כהה [T]" : "מצב עץ [T]")
        : (isWood ? "Dark [T]" : "Wood [T]");
    drawButtonCentered(themeButton, themeLabel, 14.5f, themeBtnCol, WHITE);

    bool resetHovered = CheckCollisionPointRec(virtualMouse, resetButton);
    Color resetColor = resetHovered ? Color{ 234, 88, 12, 255 } : Color{ 194, 65, 12, 255 };
    drawButtonCentered(resetButton, isHeb ? "איפוס [C]" : "Reset [C]", 14.5f, resetColor, WHITE);

    bool rollHovered = CheckCollisionPointRec(virtualMouse, newRollButton);
    Color rollColor = rollHovered ? Color{ 13, 148, 136, 255 } : Color{ 15, 118, 110, 255 };
    drawButtonCentered(newRollButton, isHeb ? "הגרלה חדשה" : "New Roll", 14.5f, rollColor, WHITE);

    bool quitHovered = CheckCollisionPointRec(virtualMouse, quitButton);
    Color quitColor = quitHovered ? Color{ 239, 68, 68, 255 } : Color{ 185, 28, 28, 255 };
    drawButtonCentered(quitButton, isHeb ? "יציאה" : "Quit", 14.5f, quitColor, WHITE);

    // Second-Row Piece & Solver Controls: Rotate [R], Flip [F], Undo [Z], Hint [H], Solve [S]
    bool hasHeld = (heldPieceId != -1);
    bool rotHovered = CheckCollisionPointRec(virtualMouse, rotateButton);
    bool flipHovered = CheckCollisionPointRec(virtualMouse, flipButton);

    Color actionBg = hasHeld
        ? (isWood ? Color{ 37, 99, 235, 255 } : Color{ 56, 189, 248, 255 })
        : (isWood ? Color{ 214, 202, 184, 255 } : Color{ 30, 41, 59, 255 });
    Color actionHoverBg = hasHeld
        ? (isWood ? Color{ 29, 78, 216, 255 } : Color{ 14, 165, 233, 255 })
        : actionBg;
    Color actionTextCol = hasHeld
        ? (isWood ? WHITE : Color{ 15, 23, 42, 255 })
        : (isWood ? Color{ 141, 120, 98, 255 } : Color{ 100, 116, 139, 255 });

    drawButtonCentered(rotateButton, isHeb ? "סיבוב [R]" : "Rotate [R]", 14.0f, rotHovered ? actionHoverBg : actionBg, actionTextCol);
    drawButtonCentered(flipButton,   isHeb ? "היפוך [F]" : "Flip [F]",   14.0f, flipHovered ? actionHoverBg : actionBg, actionTextCol);

    bool canUndo = !undoStack.empty();
    bool undoHovered = CheckCollisionPointRec(virtualMouse, undoButton);
    Color undoBg = canUndo
        ? (isWood ? (undoHovered ? Color{ 126, 34, 206, 255 } : Color{ 147, 51, 234, 255 })
                  : (undoHovered ? Color{ 168, 85, 247, 255 } : Color{ 147, 51, 234, 255 }))
        : (isWood ? Color{ 214, 202, 184, 255 } : Color{ 30, 41, 59, 255 });
    Color undoTextCol = canUndo ? WHITE : (isWood ? Color{ 141, 120, 98, 255 } : Color{ 100, 116, 139, 255 });
    drawButtonCentered(undoButton, isHeb ? "בטל [Z]" : "Undo [Z]", 14.0f, undoBg, undoTextCol);

    bool isSolved = board.isSolved();
    bool hintHovered = CheckCollisionPointRec(virtualMouse, hintButton);
    Color hintBg = !isSolved
        ? (hintHovered ? Color{ 217, 119, 6, 255 } : Color{ 180, 83, 9, 255 })
        : (isWood ? Color{ 214, 202, 184, 255 } : Color{ 30, 41, 59, 255 });
    Color hintTextCol = !isSolved ? WHITE : (isWood ? Color{ 141, 120, 98, 255 } : Color{ 100, 116, 139, 255 });
    drawButtonCentered(hintButton, isHeb ? "רמז [H]" : "Hint [H]", 14.0f, hintBg, hintTextCol);

    bool solveHovered = CheckCollisionPointRec(virtualMouse, solveButton);
    Color solveBg = !isSolved
        ? (solveHovered ? Color{ 22, 163, 74, 255 } : Color{ 21, 128, 61, 255 })
        : (isWood ? Color{ 214, 202, 184, 255 } : Color{ 30, 41, 59, 255 });
    Color solveTextCol = !isSolved ? WHITE : (isWood ? Color{ 141, 120, 98, 255 } : Color{ 100, 116, 139, 255 });
    drawButtonCentered(solveButton, isHeb ? "פתור [S]" : "Solve [S]", 14.0f, solveBg, solveTextCol);

    // Symmetrical Tray Panel aligned strictly with side panel & board bottom
    float trayTop = 170.0f;
    float boardBottom = getBoardOffsetY() + Board::SIZE * CELL_SIZE + 16.0f;
    Rectangle trayPanel = {
        panelX,
        trayTop,
        static_cast<float>(PANEL_W),
        boardBottom - trayTop
    };
    DrawRectangleRounded(trayPanel, 0.04f, 4, isWood ? Color{ 235, 226, 210, 255 } : Color{ 30, 41, 59, 255 });
    DrawRectangleRoundedLinesEx(trayPanel, 0.04f, 4, 2.0f, isWood ? Color{ 205, 190, 168, 255 } : Color{ 51, 65, 85, 255 });
}

void GameUI::drawOpponentMiniBoard() const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    bool isHeb = (currentLang == Language::Hebrew);

    float panelX = getSidePanelX();
    float py = getBoardOffsetY() + Board::SIZE * CELL_SIZE + 26.0f;
    float pw = static_cast<float>(PANEL_W);
    float ph = 48.0f;

    Color cardBg = isWood ? Color{ 232, 221, 203, 255 } : Color{ 30, 41, 59, 255 };
    Color borderCol = isWood ? Color{ 15, 118, 110, 255 } : Color{ 56, 189, 248, 255 };
    Color textCol = isWood ? Color{ 62, 39, 35, 255 } : Color{ 248, 250, 252, 255 };

    DrawRectangleRounded({ panelX, py, pw, ph }, 0.25f, 4, cardBg);
    DrawRectangleRoundedLinesEx({ panelX, py, pw, ph }, 0.25f, 4, 1.8f, borderCol);

    float miniCell = 6.0f;
    float gridX = panelX + 14.0f;
    float gridY = py + (ph - Board::SIZE * miniCell) * 0.5f;

    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            int val = netManager.getOpponentCell(r, c);
            Color cellCol = isWood ? Color{ 212, 185, 148, 255 } : Color{ 51, 65, 85, 255 };
            if (val == static_cast<int>(CellState::Blocker)) {
                cellCol = isWood ? Color{ 109, 76, 53, 255 } : Color{ 226, 185, 130, 255 };
            } else if (val >= 1 && val <= Board::NUM_PIECES) {
                cellCol = pieceColors[val];
            }
            DrawRectangle(static_cast<int>(gridX + c * miniCell),
                          static_cast<int>(gridY + r * miniCell),
                          static_cast<int>(miniCell - 1),
                          static_cast<int>(miniCell - 1), cellCol);
        }
    }

    char oppBuf[96];
    if (isHeb) {
        std::snprintf(oppBuf, sizeof(oppBuf), "יריב חי (%s): %d / 29 משבצות",
                      netManager.getOpponentName().c_str(), netManager.getOpponentFilledCount());
    } else {
        std::snprintf(oppBuf, sizeof(oppBuf), "Live Rival (%s): %d / 29 cells",
                      netManager.getOpponentName().c_str(), netManager.getOpponentFilledCount());
    }
    drawTextSmooth(oppBuf, gridX + Board::SIZE * miniCell + 14.0f, py + 15.0f, 15.0f, textCol);
}

void GameUI::drawBoardGrid(const Board& board, Vector2 shakeOffset) const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    float bx = getBoardOffsetX() + shakeOffset.x;
    float by = getBoardOffsetY() + shakeOffset.y;
    float boardPixelSize = Board::SIZE * CELL_SIZE;

    DrawRectangleRounded({ bx - 10, by - 6, boardPixelSize + 26, boardPixelSize + 26 }, 0.04f, 4,
                         Fade(isWood ? Color{ 62, 39, 35, 255 } : BLACK, 0.35f));

    Color outerFrame = isWood ? Color{ 109, 76, 53, 255 } : Color{ 30, 41, 59, 255 };
    Color innerBed = isWood ? Color{ 156, 120, 84, 255 } : Color{ 22, 31, 46, 255 };
    Color labelCol = isWood ? Color{ 109, 76, 53, 255 } : Color{ 148, 163, 184, 255 };

    DrawRectangleRounded({ bx - 16, by - 16, boardPixelSize + 32, boardPixelSize + 32 }, 0.04f, 4, outerFrame);
    DrawRectangleRounded({ bx - 6, by - 6, boardPixelSize + 12, boardPixelSize + 12 }, 0.02f, 4, innerBed);

    int blockerIndex = 0;

    for (int r = 0; r < Board::SIZE; ++r) {
        std::string rowText(1, static_cast<char>('A' + r));
        float textY = by + r * CELL_SIZE + (CELL_SIZE * 0.5f) - 10.0f;
        drawTextSmooth(rowText, bx - 36.0f, textY, 20, labelCol);

        for (int c = 0; c < Board::SIZE; ++c) {
            if (r == 0) {
                std::string colText(1, static_cast<char>('1' + c));
                float textX = bx + c * CELL_SIZE + (CELL_SIZE * 0.5f) - 6.0f;
                drawTextSmooth(colText, textX, by - 36.0f, 20, labelCol);
            }

            float x = bx + c * CELL_SIZE;
            float y = by + r * CELL_SIZE;
            int cellVal = board.getCell(r, c);

            bool isEven = ((r + c) % 2 == 0);
            Color slotColor = isWood
                ? (isEven ? Color{ 242, 232, 213, 255 } : Color{ 212, 185, 148, 255 })
                : (isEven ? Color{ 56, 72, 94, 255 } : Color{ 38, 50, 68, 255 });
            Color slotBorder = isWood ? Color{ 166, 134, 98, 255 } : Color{ 71, 88, 115, 255 };

            Rectangle slotRect = { x + 2.5f, y + 2.5f, CELL_SIZE - 5.0f, CELL_SIZE - 5.0f };
            DrawRectangleRounded(slotRect, 0.16f, 4, slotColor);
            DrawRectangleRoundedLinesEx(slotRect, 0.16f, 4, 1.8f, slotBorder);

            if (cellVal == static_cast<int>(CellState::Blocker)) {
                float dropOffsetY = 0.0f;
                float scaleFactor = 1.0f;
                if (blockerAnimTimer > 0.0f) {
                    float normalized = 1.0f - (blockerAnimTimer / 0.35f);
                    float staggered = std::clamp((normalized * 1.4f) - (blockerIndex * 0.06f), 0.0f, 1.0f);
                    dropOffsetY = (1.0f - staggered) * -28.0f;
                    scaleFactor = 0.55f + 0.45f * staggered;
                }
                blockerIndex++;

                float cx = x + CELL_SIZE * 0.5f;
                float cy = y + CELL_SIZE * 0.5f + dropOffsetY;
                float radius = (CELL_SIZE * 0.35f) * scaleFactor;

                DrawCircle(static_cast<int>(cx + 2), static_cast<int>(cy + 4), radius, Fade(BLACK, 0.35f));
                DrawCircle(static_cast<int>(cx), static_cast<int>(cy), radius,
                           isWood ? Color{ 252, 246, 235, 255 } : Color{ 226, 185, 130, 255 });
                DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), radius,
                                isWood ? Color{ 148, 108, 68, 255 } : Color{ 146, 105, 58, 255 });
                DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), radius * 0.72f,
                                isWood ? Color{ 186, 150, 108, 255 } : Color{ 180, 140, 90, 255 });
                DrawCircle(static_cast<int>(cx - radius * 0.28f), static_cast<int>(cy - radius * 0.28f),
                           radius * 0.16f, WHITE);
            } else if (cellVal >= 1 && cellVal <= Board::NUM_PIECES) {
                float flash = (cellVal == lastPlacedPieceId && placeFlashTimer > 0.0f)
                    ? (placeFlashTimer / 0.28f)
                    : 0.0f;
                drawStyledBlock(x, y, static_cast<float>(CELL_SIZE), pieceColors[cellVal], false, flash,
                                board.isRestrictedPiece(cellVal));
            }
        }
    }
}

void GameUI::drawProgressBar(const Board& board) const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    bool isHeb = (currentLang == Language::Hebrew);

    float bx = getBoardOffsetX() - 16.0f;
    float by = getBoardOffsetY() + Board::SIZE * CELL_SIZE + 26.0f;
    float bw = Board::SIZE * CELL_SIZE + 32.0f;
    float bh = 28.0f;

    int filledCells = 0;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (board.getCell(r, c) >= 1) filledCells++;
        }
    }

    Color trackBg = isWood ? Color{ 226, 214, 194, 255 } : Color{ 30, 41, 59, 255 };
    Color fillCol = board.isSolved()
        ? (isWood ? Color{ 22, 163, 74, 255 } : Color{ 52, 211, 153, 255 })
        : (isWood ? Color{ 15, 118, 110, 255 } : Color{ 56, 189, 248, 255 });

    DrawRectangleRounded({ bx, by, bw, bh }, 0.45f, 4, trackBg);
    if (displayedProgress > 0.01f) {
        float fillW = std::max(18.0f, (bw - 4.0f) * displayedProgress);
        DrawRectangleRounded({ bx + 2.0f, by + 2.0f, fillW, bh - 4.0f }, 0.45f, 4, fillCol);
    }

    char progText[64];
    if (isHeb) {
        std::snprintf(progText, sizeof(progText), "התקדמות: %d / 29 משבצות", filledCells);
    } else {
        std::snprintf(progText, sizeof(progText), "Progress: %d / 29 cells", filledCells);
    }

    auto it = visualTextCache.find(progText);
    if (it == visualTextCache.end()) {
        it = visualTextCache.emplace(progText, prepareVisualText(progText)).first;
    }
    Vector2 tSize = MeasureTextEx(uiFont, it->second.c_str(), 14.0f, 0.6f);
    Color textCol = (displayedProgress > 0.55f) ? WHITE : (isWood ? Color{ 62, 39, 35, 255 } : Color{ 226, 232, 240, 255 });
    DrawTextEx(uiFont, it->second.c_str(), { bx + (bw - tSize.x) * 0.5f, by + (bh - tSize.y) * 0.5f }, 14.0f, 0.6f, textCol);
}

void GameUI::drawTrayPieces(const Board& board, Vector2 virtualMouse) const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    int hoveredTrayId = (!isProfileModalOpen && heldPieceId == -1) ? getTrayPieceAt(virtualMouse, board) : -1;

    for (int id = 1; id <= Board::NUM_PIECES; ++id) {
        const Piece& piece = board.getPiece(id);
        bool isUnavailable = board.isPiecePlaced(id) || (id == heldPieceId);
        bool isHovered = (id == hoveredTrayId);
        bool restricted = board.isRestrictedPiece(id);

        Vector2 basePos = getTrayPieceBasePos(id);

        if (isHovered) {
            int maxR = 0, maxC = 0;
            for (const auto& cell : piece.getCells()) {
                maxR = std::max(maxR, cell.r);
                maxC = std::max(maxC, cell.c);
            }
            Rectangle hoverBox = {
                basePos.x - 8.0f,
                basePos.y - 25.0f,
                (maxC + 1) * TRAY_CELL_SIZE + 16.0f,
                (maxR + 1) * TRAY_CELL_SIZE + 32.0f
            };
            DrawRectangleRounded(hoverBox, 0.18f, 4, Fade(pieceColors[id], isWood ? 0.18f : 0.25f));
            DrawRectangleRoundedLinesEx(hoverBox, 0.18f, 4, 2.2f, restricted ? Color{ 250, 204, 21, 255 } : pieceColors[id]);
        }

        std::string label = std::to_string(id) + " - " + piece.getName() + (restricted ? " *" : "");
        Color labelColor = isUnavailable
            ? (isWood ? Color{ 185, 170, 150, 255 } : Color{ 71, 85, 105, 255 })
            : (restricted
                ? (isWood ? Color{ 180, 83, 9, 255 } : Color{ 250, 204, 21, 255 })
                : (isHovered ? pieceColors[id] : (isWood ? Color{ 93, 64, 55, 255 } : Color{ 203, 213, 225, 255 })));

        drawTextSmooth(label, basePos.x, basePos.y - 21.0f, isHovered ? 16.0f : 15.0f, labelColor);

        for (const auto& cell : piece.getCells()) {
            float px = basePos.x + cell.c * TRAY_CELL_SIZE;
            float py = basePos.y + cell.r * TRAY_CELL_SIZE - (isHovered ? 3.0f : 0.0f);

            if (isUnavailable) {
                Color emptySlotCol = isWood ? Color{ 214, 202, 184, 150 } : Color{ 51, 65, 85, 110 };
                DrawRectangleRounded({ px + 2, py + 2, TRAY_CELL_SIZE - 4, TRAY_CELL_SIZE - 4 },
                                     0.2f, 4, emptySlotCol);
            } else {
                drawStyledBlock(px, py, static_cast<float>(TRAY_CELL_SIZE), pieceColors[id], isHovered, 0.0f, restricted);
                if (isHovered) {
                    DrawRectangleRoundedLinesEx({ px + 1.5f, py + 1.5f, TRAY_CELL_SIZE - 3.0f, TRAY_CELL_SIZE - 3.0f },
                                                0.22f, 4, 2.0f, WHITE);
                }
            }
        }
    }
}
void GameUI::drawHeldPieceAndGhost(const Board& board, Vector2 virtualMouse) const {
    if (heldPieceId == -1) return;

    const Piece& piece = board.getPiece(heldPieceId);
    bool restricted = board.isRestrictedPiece(heldPieceId);
    float bx = getBoardOffsetX();
    float by = getBoardOffsetY();
    Vector2 topLeft = { virtualMouse.x - dragOffset.x, virtualMouse.y - dragOffset.y };
    Point target = screenToBoardCell(topLeft);

    if (target.r >= -2 && target.r < Board::SIZE + 2 && target.c >= -2 && target.c < Board::SIZE + 2) {
        bool valid = board.canPlacePiece(heldPieceId, target.r, target.c);
        Color ghostFill = valid ? Fade({ 22, 163, 74, 255 }, 0.35f) : Fade({ 220, 38, 38, 255 }, 0.35f);
        Color ghostOutline = valid ? Color{ 21, 128, 61, 240 } : Color{ 185, 28, 28, 240 };

        // Highlight orthogonally adjacent forbidden perimeter when holding a restricted piece
        if (restricted) {
            const int dr[4] = { -1, 1, 0, 0 };
            const int dc[4] = { 0, 0, -1, 1 };
            for (const auto& cell : piece.getCells()) {
                int r = target.r + cell.r;
                int c = target.c + cell.c;
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];
                    if (nr >= 0 && nr < Board::SIZE && nc >= 0 && nc < Board::SIZE) {
                        int neighborVal = board.getCell(nr, nc);
                        if (neighborVal >= 1 && neighborVal <= Board::NUM_PIECES &&
                            neighborVal != heldPieceId && board.isRestrictedPiece(neighborVal)) {
                            float nx = bx + nc * CELL_SIZE;
                            float ny = by + nr * CELL_SIZE;
                            DrawRectangleRoundedLinesEx({ nx + 2, ny + 2, CELL_SIZE - 4, CELL_SIZE - 4 },
                                                        0.18f, 4, 3.0f, Color{ 239, 68, 68, 245 });
                        }
                    }
                }
            }
        }

        for (const auto& cell : piece.getCells()) {
            int r = target.r + cell.r;
            int c = target.c + cell.c;
            if (r >= 0 && r < Board::SIZE && c >= 0 && c < Board::SIZE) {
                float gx = bx + c * CELL_SIZE;
                float gy = by + r * CELL_SIZE;
                DrawRectangleRounded({ gx + 3, gy + 3, CELL_SIZE - 6, CELL_SIZE - 6 }, 0.18f, 4, ghostFill);
                DrawRectangleRoundedLinesEx({ gx + 3, gy + 3, CELL_SIZE - 6, CELL_SIZE - 6 }, 0.18f, 4, 2.0f, ghostOutline);
            }
        }
    }

    bool overActionButtons = CheckCollisionPointRec(virtualMouse, rotateButton) ||
                             CheckCollisionPointRec(virtualMouse, flipButton) ||
                             CheckCollisionPointRec(virtualMouse, undoButton) ||
                             CheckCollisionPointRec(virtualMouse, hintButton) ||
                             CheckCollisionPointRec(virtualMouse, solveButton);

    Vector2 drawOrigin = overActionButtons
        ? Vector2{ bx + CELL_SIZE * 2.0f, by + CELL_SIZE * 2.0f }
        : topLeft;

    for (const auto& cell : piece.getCells()) {
        float px = drawOrigin.x + cell.c * CELL_SIZE;
        float py = drawOrigin.y + cell.r * CELL_SIZE;
        drawStyledBlock(px, py, static_cast<float>(CELL_SIZE), pieceColors[heldPieceId], true, 0.0f, restricted);
    }
}

void GameUI::drawWinBanner() const {
    bool isHeb = (currentLang == Language::Hebrew);
    float bx = getBoardOffsetX();
    float by = getBoardOffsetY() + 160.0f;
    float bw = Board::SIZE * CELL_SIZE;

    bool opponentWonFirst = (matchOutcome == 2);
    Color bannerBg = opponentWonFirst
        ? Color{ 185, 28, 28, 245 }
        : (solvedByAutoSolver ? Color{ 30, 64, 175, 245 } : Color{ 21, 128, 61, 245 });
    Color bannerBorder = opponentWonFirst
        ? Color{ 252, 165, 165, 255 }
        : (solvedByAutoSolver ? Color{ 56, 189, 248, 255 } : Color{ 250, 204, 21, 255 });

    DrawRectangleRounded({ bx + 6, by + 8, bw, 115.0f }, 0.15f, 4, Fade(BLACK, 0.45f));
    DrawRectangleRounded({ bx, by, bw, 115.0f }, 0.15f, 4, bannerBg);
    DrawRectangleRoundedLinesEx({ bx, by, bw, 115.0f }, 0.15f, 4, 2.5f, bannerBorder);

    if (opponentWonFirst) {
        char sub[96];
        if (isHeb) {
            drawTextSmooth("היריב סיים ראשון!", bx + 105, by + 22, 28, WHITE);
            std::snprintf(sub, sizeof(sub), "%s סיים תוך %.1f שניות", netManager.getOpponentName().c_str(), opponentFinalTime);
            drawTextSmooth(sub, bx + 115, by + 70, 16, { 254, 226, 226, 255 });
        } else {
            drawTextSmooth("OPPONENT FINISHED FIRST!", bx + 32, by + 22, 25, WHITE);
            std::snprintf(sub, sizeof(sub), "%s solved in %.1fs", netManager.getOpponentName().c_str(), opponentFinalTime);
            drawTextSmooth(sub, bx + 125, by + 70, 16, { 254, 226, 226, 255 });
        }
        return;
    }

    if (isHeb) {
        std::string headline = (matchOutcome == 1)
            ? "ניצחת בתחרות האונליין!"
            : (solvedByAutoSolver ? "הלוח נפתר ע\"י האלגוריתם" : "הלוח נפתר בהצלחה!");
        drawTextSmooth(headline, bx + 75, by + 22, 27, WHITE);
        drawTextSmooth("לחצי על SPACE או על 'הגרלה חדשה' למשחק נוסף", bx + 48, by + 70, 15, { 220, 252, 231, 255 });
    } else {
        std::string headline = (matchOutcome == 1)
            ? "YOU WON THE LIVE MATCH!"
            : (solvedByAutoSolver ? "SOLVED BY ALGORITHM" : "PUZZLE SOLVED!");
        drawTextSmooth(headline, bx + 45, by + 22, 25, WHITE);
        drawTextSmooth("Press [SPACE] or click 'New Roll' to play again", bx + 34, by + 70, 15, { 220, 252, 231, 255 });
    }
}

void GameUI::drawProfileModal(Vector2 virtualMouse, Difficulty currentDiff) const {
    bool isWood = (currentTheme == ThemeMode::LightWood);
    bool isHeb = (currentLang == Language::Hebrew);
    int diffIdx = static_cast<int>(currentDiff);

    DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(BLACK, isStartupScreen ? 0.72f : 0.55f));

    Rectangle modalBox = { 320.0f, 110.0f, 500.0f, 445.0f };
    Color panelBg = isWood ? Color{ 246, 241, 231, 255 } : Color{ 30, 41, 59, 255 };
    Color textCol = isWood ? Color{ 62, 39, 35, 255 } : Color{ 248, 250, 252, 255 };
    Color subCol = isWood ? Color{ 121, 85, 72, 255 } : Color{ 148, 163, 184, 255 };

    DrawRectangleRounded({ modalBox.x + 6, modalBox.y + 8, modalBox.width, modalBox.height }, 0.06f, 4, Fade(BLACK, 0.45f));
    DrawRectangleRounded(modalBox, 0.06f, 4, panelBg);
    DrawRectangleRoundedLinesEx(modalBox, 0.06f, 4, 2.0f, isWood ? Color{ 166, 134, 98, 255 } : Color{ 71, 85, 105, 255 });

    const char* diffNamesHeb[] = { "מתחילים", "צעירים", "מתקדמים", "מומחים", "אלופים" };
    const char* diffNamesEng[] = { "Beginner", "Junior", "Advanced", "Expert", "Champions" };

    if (isHeb) {
        std::string title = isStartupScreen
            ? "טבלת שיאים ובחירת שחקן"
            : (std::string("לוח שיאים - שלב ") + diffNamesHeb[diffIdx]);
        drawTextSmooth(title, modalBox.x + 25.0f, modalBox.y + 18.0f, 20, textCol);
        drawTextSmooth("מדורג לפי השיא האישי המהיר ביותר בשלב הנוכחי:", modalBox.x + 25.0f, modalBox.y + 52.0f, 13.5f, subCol);
    } else {
        std::string title = isStartupScreen
            ? "LEADERBOARD & PLAYER SELECT"
            : (std::string("LEADERBOARD - ") + diffNamesEng[diffIdx]);
        drawTextSmooth(title, modalBox.x + 25.0f, modalBox.y + 18.0f, 19, textCol);
        drawTextSmooth("Ranked by fastest personal best in current level:", modalBox.x + 25.0f, modalBox.y + 52.0f, 13.5f, subCol);
    }

    Rectangle modalLangBtn = { modalBox.x + modalBox.width - 122.0f, modalBox.y + 14.0f, 68.0f, 32.0f };
    Color langBg = isWood ? Color{ 212, 185, 148, 255 } : Color{ 51, 65, 85, 255 };
    drawButtonCentered(modalLangBtn, isHeb ? "EN" : "עברית", 14.0f, langBg, textCol);

    Rectangle closeBtn = { modalBox.x + modalBox.width - 44.0f, modalBox.y + 14.0f, 32.0f, 32.0f };
    drawButtonCentered(closeBtn, "X", 16.0f, Color{ 220, 38, 38, 255 }, WHITE);

    int activeIdx = getActiveProfileIndex();
    int maxVisible = std::min(5, static_cast<int>(profiles.size()));
    for (int i = 0; i < maxVisible; ++i) {
        const auto& p = profiles[i];
        Rectangle rowRect = { modalBox.x + 25.0f, modalBox.y + 92.0f + i * 48.0f, modalBox.width - 50.0f, 40.0f };
        bool isSelected = (i == activeIdx);
        bool rowHovered = CheckCollisionPointRec(virtualMouse, rowRect);

        Color rowBg = isSelected
            ? (isWood ? Color{ 212, 185, 148, 255 } : Color{ 56, 72, 94, 255 })
            : (rowHovered ? (isWood ? Color{ 232, 221, 203, 255 } : Color{ 43, 56, 74, 255 })
                          : (isWood ? Color{ 238, 230, 216, 255 } : Color{ 22, 31, 46, 255 }));

        DrawRectangleRounded(rowRect, 0.22f, 4, rowBg);
        if (isSelected) {
            DrawRectangleRoundedLinesEx(rowRect, 0.22f, 4, 2.0f, isWood ? Color{ 15, 118, 110, 255 } : Color{ 56, 189, 248, 255 });
        }

        double bestT = p.bestTimeSec[diffIdx];
        int winsCount = p.wins[diffIdx];

        Color rankCol = subCol;
        if (i == 0 && bestT >= 0.0) rankCol = isWood ? Color{ 180, 83, 9, 255 } : Color{ 250, 204, 21, 255 };
        else if (i == 1 && bestT >= 0.0) rankCol = isWood ? Color{ 100, 116, 139, 255 } : Color{ 203, 213, 225, 255 };
        else if (i == 2 && bestT >= 0.0) rankCol = Color{ 180, 105, 50, 255 };

        std::string rankStr = "#" + std::to_string(i + 1);
        drawTextSmooth(rankStr, rowRect.x + 12.0f, rowRect.y + 11.0f, 15, rankCol);
        drawTextSmooth(p.name, rowRect.x + 48.0f, rowRect.y + 11.0f, 16, textCol);

        char statsBuf[64];
        if (bestT < 0.0) {
            std::snprintf(statsBuf, sizeof(statsBuf), isHeb ? "ניצחונות: %d  |  שיא: --:--" : "Wins: %d  |  Best: --:--", winsCount);
        } else {
            int bSec = static_cast<int>(bestT);
            std::snprintf(statsBuf, sizeof(statsBuf), isHeb ? "ניצחונות: %d  |  שיא: %02d:%02d" : "Wins: %d  |  Best: %02d:%02d",
                          winsCount, bSec / 60, bSec % 60);
        }
        drawTextSmooth(statsBuf, rowRect.x + 225.0f, rowRect.y + 12.0f, 14, subCol);
    }

    // New Player Input Box
    Rectangle inputBox = { modalBox.x + 25.0f, modalBox.y + modalBox.height - 62.0f, 310.0f, 38.0f };
    DrawRectangleRounded(inputBox, 0.22f, 4, isWood ? WHITE : Color{ 15, 23, 42, 255 });
    DrawRectangleRoundedLinesEx(inputBox, 0.22f, 4, 2.0f, isWood ? Color{ 15, 118, 110, 255 } : Color{ 56, 189, 248, 255 });

    bool showCaret = (static_cast<int>(GetTime() * 2.0) % 2 == 0);
    std::string placeholder = isHeb ? "הקלידי שם שחקן חדש..." : "Type new player name...";
    std::string displayInput = newProfileInput.empty()
        ? (showCaret ? "|" : placeholder)
        : (newProfileInput + (showCaret ? "|" : ""));
    Color inputCol = newProfileInput.empty() ? subCol : textCol;
    drawTextSmooth(displayInput, inputBox.x + 12.0f, inputBox.y + 10.0f, 15, inputCol);

    Rectangle addBtn = { modalBox.x + 345.0f, modalBox.y + modalBox.height - 62.0f, 130.0f, 38.0f };
    Color addBtnCol = newProfileInput.empty()
        ? (isWood ? Color{ 185, 170, 150, 255 } : Color{ 51, 65, 85, 255 })
        : Color{ 15, 118, 110, 255 };
    drawButtonCentered(addBtn, isHeb ? "+ הוסף שחקן" : "+ Add Player", 15.0f, addBtnCol, WHITE);
}


void GameUI::cycleDifficulty(Board& board) {
    int next = (static_cast<int>(board.getDifficulty()) + 1) % 5;
    board.setDifficulty(static_cast<Difficulty>(next));
    resetCurrentBoardPieces(board);
    undoStack.clear();
    elapsedTime = 0.0;
    timerRunning = true;

    bool isHeb = (currentLang == Language::Hebrew);
    switch (board.getDifficulty()) {
        case Difficulty::Beginner:
            solverStatusMsg = isHeb ? "שלב מתחילים: מותר להניח את כל החלקים בכל מקום"
                                    : "Beginner: All pieces can be placed anywhere";
            break;
        case Difficulty::Junior:
            solverStatusMsg = isHeb ? "שלב צעירים: חלקים 1 ו-2 לא יכולים להיות צמודים"
                                    : "Junior: Pieces 1 & 2 cannot touch orthogonally";
            break;
        case Difficulty::Advanced:
            solverStatusMsg = isHeb ? "שלב מתקדמים: חלקים 1, 2 ו-3 לא יכולים להיות צמודים"
                                    : "Advanced: Pieces 1, 2 & 3 cannot touch orthogonally";
            break;
        case Difficulty::Expert:
            solverStatusMsg = isHeb ? "שלב מומחים: חלקים 2, 3 ו-4 לא יכולים להיות צמודים"
                                    : "Expert: Pieces 2, 3 & 4 cannot touch orthogonally";
            break;
        case Difficulty::Champions:
            solverStatusMsg = isHeb ? "שלב אלופים: חלקים 1, 2, 3 ו-4 לא יכולים להיות צמודים"
                                    : "Champions: Pieces 1, 2, 3 & 4 cannot touch orthogonally";
            break;
    }
    solverStatusTimer = 4.5f;
    PlaySound(sfxRotate);
}