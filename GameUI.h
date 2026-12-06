// GameUI.h
#pragma once
#include "raylib.h"
#include "Board.h"
#include "Solver.h"
#include "NetworkManager.h"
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
    std::array<int, 5> wins = { 0, 0, 0, 0, 0 };
    std::array<double, 5> bestTimeSec = { -1.0, -1.0, -1.0, -1.0, -1.0 };
};

struct ConfettiParticle {
    Vector2 pos;
    Vector2 vel;
    Color color;
    float size;
    float rotation;
};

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

    // Top control buttons
    Rectangle profileButton;
    Rectangle onlineButton;
    Rectangle langButton;
    Rectangle themeButton;
    Rectangle undoButton;
    Rectangle resetButton;
    Rectangle newRollButton;
    Rectangle quitButton;

    // Second-row piece manipulation & solver buttons
    Rectangle rotateButton;
    Rectangle flipButton;
    Rectangle hintButton;
    Rectangle solveButton;

    // Theme, language & smooth font rendering
    ThemeMode currentTheme;
    Language currentLang;
    Font uiFont;
    bool customFontLoaded;

    mutable std::unordered_map<std::string, std::string> visualTextCache;

    // Multi-user profile system
    std::vector<UserProfile> profiles;
    std::string activeProfileName;
    bool isProfileModalOpen;
    bool isStartupScreen;
    bool shouldExitGame;
    std::string newProfileInput;

    // Multiplayer & Room Code state
    NetworkManager netManager;
    bool isMultiplayerModalOpen;
    std::string joinCodeInput;
    bool matchStarted;
    int matchOutcome; // 0 = active/none, 1 = local player won, 2 = opponent won
    double opponentFinalTime;

    // 9 distinct colors for the 9 pieces
    std::array<Color, Board::NUM_PIECES + 1> pieceColors;

    // Hybrid Drag & Click-to-Place state
    int heldPieceId;
    Vector2 dragOffset;
    Vector2 pickupMousePos;
    bool isClickHoldMode;

    // Undo stack
    std::vector<BoardSnapshot> undoStack;

    // Bitboard Solver & status feedback state
    Solver solver;
    bool solvedByAutoSolver;
    std::string solverStatusMsg;
    float solverStatusTimer;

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
    int getActiveProfileIndex() const;
    void switchProfile(int index, Board& board);
    void createOrSelectProfile(const std::string& rawName, Board& board);
    void sortProfilesForLeaderboard(Difficulty diff);
    
    // Undo history helpers
    void pushUndoSnapshot(const Board& board);
    void performUndo(Board& board);

    // Solver helpers
    bool applySolvedPieceToBoard(Board& board, const SolvedPiecePlacement& placement);
    void triggerHint(Board& board);
    void triggerAutoSolve(Board& board);

    // Coordinate scaling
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
    void updateMultiplayerModal(Board& board, Vector2 virtualMouse);
    void startMultiplayerMatchAsHost(Board& board);
    void syncMultiplayerState(Board& board);

    // Smooth font drawing helpers
    void drawTextSmooth(const std::string& text, float x, float y, float fontSize, Color color) const;
    void drawButtonCentered(Rectangle rect, const std::string& label, float fontSize, Color bgColor, Color textColor) const;

    // Styled rendering helpers
    void drawStyledBlock(float x, float y, float size, Color baseColor, bool elevated,
                         float flashAlpha = 0.0f, bool isRestricted = false) const; 
    void drawHeaderAndControls(const Board& board, Vector2 virtualMouse) const;
    void drawBoardGrid(const Board& board, Vector2 shakeOffset) const;
    void drawProgressBar(const Board& board) const;
    void drawTrayPieces(const Board& board, Vector2 virtualMouse) const;
    void drawOpponentMiniBoard() const;
    void drawHeldPieceAndGhost(const Board& board, Vector2 virtualMouse) const;
    void drawWinBanner() const;
    void drawProfileModal(Vector2 virtualMouse, Difficulty currentDiff) const;
    void drawMultiplayerModal(Vector2 virtualMouse) const;

public:
    GameUI();
    ~GameUI();

    void update(Board& board);
    void draw(const Board& board) const;
    bool shouldClose() const { return shouldExitGame; }
    bool shouldQuit() const { return shouldExitGame; }
    Rectangle difficultyButton;
    void cycleDifficulty(Board& board);
};