// GameUI.h
#pragma once
#include "raylib.h"
#include "Board.h"
#include <array>
#include <vector>
#include <string>
#include <unordered_map>

enum class ThemeMode {
    LightWood,
    DarkSlate
};

enum class Language {
    English,
    Hebrew
};

struct UserProfile {
    std::string name;
    int wins = 0;
    double bestTimeSec = -1.0;
};

struct ConfettiParticle {
    Vector2 pos;
    Vector2 vel;
    Color color;
    float size;
    float rotation;
};

// Snapshot for Undo [Z] history stack
struct BoardSnapshot {
    std::array<std::array<int, Board::SIZE>, Board::SIZE> grid;
    std::array<bool, Board::NUM_PIECES + 1> placedPieces;
    std::array<std::vector<Point>, Board::NUM_PIECES + 1> pieceShapes;
};

class GameUI {
public:
    static constexpr int VIRTUAL_WIDTH = 1140;
    static constexpr int VIRTUAL_HEIGHT = 670;

private:
    static constexpr int CELL_SIZE = 72;
    static constexpr int TRAY_CELL_SIZE = 28;
    static constexpr int PANEL_W = 445;

    // Top control buttons (positions updated dynamically based on RTL/LTR language layout)
    Rectangle profileButton;
    Rectangle langButton;
    Rectangle themeButton;
    Rectangle undoButton;
    Rectangle resetButton;
    Rectangle newRollButton;
    Rectangle quitButton;

    // On-screen piece manipulation buttons
    Rectangle rotateButton;
    Rectangle flipButton;

    // Theme, language & smooth font rendering
    ThemeMode currentTheme;
    Language currentLang;
    Font uiFont;
    bool customFontLoaded;

    // Cache for BiDi-reordered strings so UTF-8 reversal runs once instead of every frame
    mutable std::unordered_map<std::string, std::string> visualTextCache;

    // Multi-user profile system
    std::vector<UserProfile> profiles;
    std::string activeProfileName;
    bool isProfileModalOpen;
    bool isStartupScreen;
    bool shouldExitGame;
    std::string newProfileInput;

    // 9 distinct colors for the 9 pieces
    std::array<Color, Board::NUM_PIECES + 1> pieceColors;

    // Hybrid Drag & Click-to-Place state
    int heldPieceId;
    Vector2 dragOffset;
    Vector2 pickupMousePos;
    bool isClickHoldMode;

    // Undo stack
    std::vector<BoardSnapshot> undoStack;

    // Timer, celebration & micro-animations
    double elapsedTime;
    bool timerRunning;
    bool winSoundPlayed;
    float shakeTimer;
    float blockerAnimTimer;
    float placeFlashTimer;
    int lastPlacedPieceId;
    float displayedProgress;
    std::vector<ConfettiParticle> confetti;

    // Synthesized sound effects
    Sound sfxPlace;
    Sound sfxRotate;
    Sound sfxInvalid;
    Sound sfxWin;

    void initFont();
    void initColors();
    void initSounds();
    static Sound createToneSound(float startFreq, float endFreq, float durationSec, float volume);

    // Dynamic RTL/LTR layout anchors
    float getBoardOffsetX() const;
    float getBoardOffsetY() const;
    float getSidePanelX() const;
    Vector2 getTrayPieceBasePos(int id) const;
    void updateControlRects();

    // UTF-8 & Hebrew BiDi visual reordering helpers
    static std::string prepareVisualText(const std::string& logicalUtf8);
    static void popLastUtf8Char(std::string& str);
    static size_t countUtf8Chars(const std::string& str);
    static std::string mapKeyToHebrewUtf8(int raylibKey);

    // Multi-user profile persistence & leaderboard sorting
    void loadProfiles();
    void saveProfiles() const;
    void sortProfilesForLeaderboard();
    int getActiveProfileIndex() const;
    void switchProfile(int index, Board& board);
    void createOrSelectProfile(const std::string& rawName, Board& board);

    // Undo history helpers
    void pushUndoSnapshot(const Board& board);
    void performUndo(Board& board);

    // Coordinate scaling for resizable window support
    Vector2 getVirtualMousePos() const;
    float getRenderScale() const;
    Vector2 getRenderOffset() const;

    void spawnConfetti();
    void updateConfetti(float dt);

    // Input & placement helpers
    int getTrayPieceAt(Vector2 virtualMouse, const Board& board) const;
    Point screenToBoardCell(Vector2 topLeftVirtual) const;
    void resetCurrentBoardPieces(Board& board);
    void attemptPlaceHeldPiece(Board& board, Vector2 virtualMouse);
    void updateProfileModal(Board& board, Vector2 virtualMouse);

    // Smooth font drawing helpers
    void drawTextSmooth(const std::string& text, float x, float y, float fontSize, Color color) const;
    void drawButtonCentered(Rectangle rect, const std::string& label, float fontSize, Color bgColor, Color textColor) const;

    // Styled rendering helpers
    void drawStyledBlock(float x, float y, float size, Color baseColor, bool elevated, float flashAlpha = 0.0f) const;
    void drawHeaderAndControls(const Board& board, Vector2 virtualMouse) const;
    void drawBoardGrid(const Board& board, Vector2 shakeOffset) const;
    void drawProgressBar(const Board& board) const;
    void drawTrayPieces(const Board& board, Vector2 virtualMouse) const;
    void drawHeldPieceAndGhost(const Board& board, Vector2 virtualMouse) const;
    void drawWinBanner() const;
    void drawProfileModal(Vector2 virtualMouse) const;

public:
    GameUI();
    ~GameUI();

    void update(Board& board);
    void draw(const Board& board) const;
    bool shouldClose() const { return shouldExitGame; }
};