// web_out/app.js
// Modern Responsive Web UI backed by the C++17 WebAssembly Bitboard Engine

import { SoundFX } from './sound.js';

const BOARD_SIZE = 6;
const TARGET_CELLS = 29;
const STORAGE_PROFILES_KEY = 'genius_square_profiles_v2';
const STORAGE_LANG_KEY = 'genius_square_lang';
const STORAGE_THEME_KEY = 'genius_square_theme';
const DEFAULT_RELAY_URL = 'wss://the-genuis-square.onrender.com';

const PIECE_COLORS = [
    '#b4a591', // 0 unused
    '#2563eb', // 1 I1
    '#854d0e', // 2 I2
    '#ea580c', // 3 I3
    '#7e22ce', // 4 L3
    '#db2777', // 5 I4
    '#16a34a', // 6 O4
    '#eab308', // 7 T4
    '#06b6d4', // 8 L4
    '#dc2626', // 9 Z4
];

const PlacementError = {
    None: 0,
    OutOfBounds: 1,
    CellOccupied: 2,
    AdjacencyRuleViolated: 3,
};

const I18N = {
    he: {
        title: 'הריבוע הגאוני',
        subtitle: 'גררי או לחצי על חלק לבחירה | לחצי על הלוח להנחה | R לסיבוב | F להיפוך',
        loadingSub: 'טוען מנוע C++ WebAssembly...',
        online: 'אונליין',
        onlineInRoom: (code) => `חדר ${code}`,
        installApp: 'התקן אפליקציה',
        installDone: 'האפליקציה הותקנה למסך הבית!',
        menuTitle: 'תפריט והגדרות',
        menuSub: 'כל פעולות המשחק, השיאים והגדרות התצוגה במקום אחד',
        menuGameSection: 'פעולות משחק',
        menuSocialSection: 'שחקנים ותחרות',
        menuSettingsSection: 'הגדרות תצוגה',
        menuSwitchPlayer: 'החלף שחקן',
        menuGlobalLb: 'שיאים משותפים',
        menuThemeDark: 'מצב כהה',
        menuThemeWood: 'מצב עץ',
        menuSoundOn: 'צליל: פועל',
        menuSoundOff: 'צליל: מושתק',
        menuInstall: 'התקן כאפליקציה למסך הבית',
        time: 'זמן',
        wins: 'ניצחונות',
        best: 'שיא',
        rotate: 'סיבוב',
        flip: 'היפוך',
        cancelHold: 'בטל בחירה',
        undo: 'בטל',
        newRoll: 'הגרלה חדשה',
        reset: 'נקה לוח',
        hint: 'רמז',
        solve: 'פתור',
        trayTitle: (left) => `חלקי הפאזל (נותרו ${left} מתוך 9)`,
        restrictedLegend: '◆ חלקים מוזהבים לא יכולים לגעת בצלע',
        progress: (n) => `התקדמות: ${n} / 29 משבצות`,
        footerHint: 'קיצורים: R סיבוב • F היפוך • Z בטל • H רמז • S פתור • Space הגרלה',
        engineBadge: 'מנוע C++17 WebAssembly Bitboard',
        diffs: ['מתחילים', 'צעירים', 'מתקדמים', 'מומחים', 'אלופים'],
        diffRules: [
            'שלב מתחילים: מותר להניח את כל החלקים בכל מקום',
            'שלב צעירים: חלקים 1 ו-2 לא יכולים לגעת זה בזה בצלע',
            'שלב מתקדמים: חלקים 1, 2 ו-3 לא יכולים לגעת זה בזה בצלע',
            'שלב מומחים: חלקים 2, 3 ו-4 לא יכולים לגעת זה בזה בצלע',
            'שלב אלופים: חלקים 1, 2, 3 ו-4 לא יכולים לגעת זה בזה בצלע',
        ],
        errAdjacency: 'אסור! בשלב זה חלקים מיוחדים אינם יכולים לגעת זה בזה בצלע',
        errOccupied: 'אסור! המשבצת כבר תפוסה על ידי חסם או חלק אחר',
        errBounds: 'אסור! החלק חורג מגבולות הלוח',
        hintNone: 'אין המשך חוקי ממצב זה — נסי לבטל מהלך [Z]',
        hintPlaced: (id, ms) => `רמז הונח (חלק #${id} | חושב ב-C++ WASM תוך ${ms} ms)`,
        solveNone: 'לא קיים פתרון ממצב הלוח הנוכחי — לחצי איפוס',
        solveDone: (ms) => `הלוח נפתר אוטומטית תוך ${ms} ms (C++ Bitboard Solver)`,
        onlineLocked: 'לא זמין במהלך תחרות אונליין',
        hostOnlyRoll: 'רק המארח (Host) יכול להתחיל הגרלה חדשה בחדר',
        winTitle: 'הלוח נפתר בהצלחה!',
        winOnlineTitle: 'ניצחת בתחרות האונליין!',
        winAlgoTitle: 'הלוח נפתר ע"י האלגוריתם',
        winLostTitle: 'היריב סיים ראשון!',
        winSubPersonal: (t) => `זמן פתרון: ${t} — כל הכבוד!`,
        winSubAlgo: 'פתרון אלגוריתמי אינו נספר לשיא האישי',
        winSubLost: (name, sec) => `${name} סיים תוך ${sec.toFixed(1)} שניות`,
        playAgain: 'הגרלה חדשה',
        profileTitle: 'טבלת שיאים ובחירת שחקן',
        profileSub: 'מדורג לפי השיא האישי המהיר ביותר בכל שלב:',
        scopeGlobal: '🌍 שיאים משותפים',
        scopeLocal: '📱 שחקנים במכשיר',
        globalLoading: 'טוען טבלת שיאים משותפת מהשרת... (אם השרת מתעורר זה יכול לקחת כמה שניות)',
        globalEmpty: 'עדיין אין שיאים בשלב זה — היי הראשונה לפתור ולהיכנס לטבלה!',
        globalNotConfigured: 'מסד הנתונים טרם חובר לשרת (SUPABASE_URL / SUPABASE_SECRET_KEY).',
        globalError: 'לא ניתן להתחבר לשרת השיאים כרגע — לחצי על רענון לניסיון נוסף.',
        profilePlaceholder: 'הקלידי שם שחקן חדש...',
        addPlayer: '+ הוסף שחקן',
        winsShort: (w) => `ניצחונות: ${w}`,
        bestShort: (b) => `שיא: ${b}`,
        mpTitle: 'תחרות אונליין ראש-בראש',
        mpSub: 'צרי חדר וקבלי קישור לשליחה למשפחה וחברים, או הצטרפי עם קוד:',
        createRoom: '+ צור חדר חדש (מארח)',
        orJoin: 'או הצטרפי לחדר קיים עם קוד',
        joinRoom: 'הצטרף לחדר',
        roleHost: 'מארח (Host)',
        roleGuest: 'אורח (Guest)',
        copyCode: '📋 העתק קוד',
        shareLink: '🔗 שתף קישור הזמנה',
        copiedCode: 'קוד החדר הועתק!',
        copiedLink: 'קישור ההזמנה הועתק — שלחי בוואטסאפ!',
        shareTitle: 'הזמנה למשחק הריבוע הגאוני',
        shareText: (code) => `בואו לשחק איתי הריבוע הגאוני! קוד חדר: ${code}`,
        mpConnecting: 'מתחבר לשרת...',
        mpWaking: 'השרת מתעורר ממצב שינה (עד ~30 שניות)... נא להמתין',
        mpWaiting: 'ממתין ליריב שיצטרף עם הקוד או הקישור שלמעלה...',
        mpHostReady: (name) => `היריב (${name}) מחובר ומוכן! בחרי רמת קושי ולחצי התחל.`,
        mpGuestWaiting: 'מחובר! ממתין למארח שיתחיל את המשחק...',
        mpMatchActive: 'המשחק פעיל! סגרי חלון זה כדי להמשיך לשחק.',
        mpDiffLabel: 'רמת קושי למשחק המשותף:',
        startMatch: '▶ התחל משחק משותף',
        leaveRoom: 'צא מהחדר',
        mpOpponentLeft: 'היריב התנתק מהחדר',
        mpConnError: 'שגיאת חיבור לשרת — נסי שוב',
        mpNotFound: 'החדר לא נמצא',
        mpFull: 'החדר מלא',
        rivalLabel: (name) => `יריב חי: ${name}`,
    },
    en: {
        title: 'The Genius Square',
        subtitle: 'Click or Drag a piece | Click board to place | R Rotate | F Flip',
        loadingSub: 'Loading C++ WebAssembly Engine...',
        online: 'Online',
        onlineInRoom: (code) => `Room ${code}`,
        installApp: 'Install App',
        installDone: 'App installed to your home screen!',
        menuTitle: 'Menu & Settings',
        menuSub: 'Game actions, leaderboard, and display preferences',
        menuGameSection: 'Game Actions',
        menuSocialSection: 'Players & Online',
        menuSettingsSection: 'Preferences',
        menuSwitchPlayer: 'Switch Player',
        menuGlobalLb: 'Global Top',
        menuThemeDark: 'Dark Mode',
        menuThemeWood: 'Wood Mode',
        menuSoundOn: 'Sound: On',
        menuSoundOff: 'Sound: Off',
        menuInstall: 'Install to Home Screen',
        time: 'Time',
        wins: 'Wins',
        best: 'Best',
        rotate: 'Rotate',
        flip: 'Flip',
        cancelHold: 'Cancel',
        undo: 'Undo',
        newRoll: 'New Roll',
        reset: 'Clear Board',
        hint: 'Hint',
        solve: 'Solve',
        trayTitle: (left) => `Puzzle Pieces (${left} / 9 left)`,
        restrictedLegend: '◆ Gold pieces cannot touch orthogonally',
        progress: (n) => `Progress: ${n} / 29 cells`,
        footerHint: 'Shortcuts: R Rotate • F Flip • Z Undo • H Hint • S Solve • Space Roll',
        engineBadge: 'C++17 WebAssembly Bitboard Engine',
        diffs: ['Beginner', 'Junior', 'Advanced', 'Expert', 'Champions'],
        diffRules: [
            'Beginner: All pieces can touch freely anywhere',
            'Junior: Pieces 1 & 2 cannot touch orthogonally',
            'Advanced: Pieces 1, 2 & 3 cannot touch orthogonally',
            'Expert: Pieces 2, 3 & 4 cannot touch orthogonally',
            'Champions: Pieces 1, 2, 3 & 4 cannot touch orthogonally',
        ],
        errAdjacency: 'Invalid! Special pieces cannot touch orthogonally in this level',
        errOccupied: 'Invalid! Cell is already occupied by a blocker or piece',
        errBounds: 'Invalid! Piece goes outside board boundaries',
        hintNone: 'No valid solution from current state — try Undo [Z]',
        hintPlaced: (id, ms) => `Hint placed (Piece #${id} | C++ WASM solved in ${ms} ms)`,
        solveNone: 'Current placements block all solutions — press Reset',
        solveDone: (ms) => `Auto-solved in ${ms} ms (C++ Bitboard Solver)`,
        onlineLocked: 'Disabled during a live online match',
        hostOnlyRoll: 'Only the Room Host can start a new roll',
        winTitle: 'Puzzle Solved!',
        winOnlineTitle: 'You Won the Live Match!',
        winAlgoTitle: 'Solved by Algorithm',
        winLostTitle: 'Opponent Finished First!',
        winSubPersonal: (t) => `Solve time: ${t} — Great job!`,
        winSubAlgo: 'Auto-solved boards do not count toward personal bests',
        winSubLost: (name, sec) => `${name} finished in ${sec.toFixed(1)}s`,
        playAgain: 'New Roll',
        profileTitle: 'Leaderboard & Player Select',
        profileSub: 'Ranked by fastest personal best in each level:',
        scopeGlobal: '🌍 Global Leaderboard',
        scopeLocal: '📱 This Device',
        globalLoading: 'Loading shared leaderboard from server... (may take a few seconds if waking up)',
        globalEmpty: 'No scores yet for this level — be the first to solve and claim #1!',
        globalNotConfigured: 'Cloud database not configured on server yet (SUPABASE_URL / SUPABASE_SECRET_KEY).',
        globalError: 'Could not reach the leaderboard server right now — click refresh to retry.',
        profilePlaceholder: 'Type new player name...',
        addPlayer: '+ Add Player',
        winsShort: (w) => `Wins: ${w}`,
        bestShort: (b) => `Best: ${b}`,
        mpTitle: 'Live Online Multiplayer',
        mpSub: 'Create a room and share an invite link, or join with a 4-char code:',
        createRoom: '+ Create New Room (Host)',
        orJoin: 'Or join an existing room by code',
        joinRoom: 'Join Room',
        roleHost: 'Host',
        roleGuest: 'Guest',
        copyCode: '📋 Copy Code',
        shareLink: '🔗 Share Invite Link',
        copiedCode: 'Room code copied!',
        copiedLink: 'Invite link copied — share with friends!',
        shareTitle: 'The Genius Square Invite',
        shareText: (code) => `Play The Genius Square with me! Room code: ${code}`,
        mpConnecting: 'Connecting to server...',
        mpWaking: 'Server is waking up from sleep (~30s on free tier)... Please wait',
        mpWaiting: 'Waiting for opponent to join using the code or link above...',
        mpHostReady: (name) => `Opponent (${name}) joined! Pick difficulty and press Start.`,
        mpGuestWaiting: 'Connected! Waiting for Host to start the match...',
        mpMatchActive: 'Match in progress! Close this dialog to play.',
        mpDiffLabel: 'Match difficulty level:',
        startMatch: '▶ Start Shared Match',
        leaveRoom: 'Leave Room',
        mpOpponentLeft: 'Opponent disconnected',
        mpConnError: 'Server connection error — please try again',
        mpNotFound: 'Room not found',
        mpFull: 'Room is full',
        rivalLabel: (name) => `Live Rival: ${name}`,
    },
};

// --- C++ WebAssembly Engine Wrapper ---
class WasmEngine {
    constructor(module) {
        this.m = module;
    }

    init() { this.m._engine_init(); }
    rollDice() { this.m._engine_roll_dice(); }
    setBlockers(csv) { this.m.ccall('engine_set_blockers', null, ['string'], [csv]); }
    clearPieces() { this.m._engine_clear_pieces(); }
    setDifficulty(diff) { this.m._engine_set_difficulty(diff); }
    getDifficulty() { return this.m._engine_get_difficulty(); }
    rotatePiece(id) { this.m._engine_rotate_piece(id); }
    flipPiece(id) { this.m._engine_flip_piece(id); }
    checkPlacement(id, r, c) { return this.m._engine_check_placement(id, r, c); }
    placePiece(id, r, c) { return this.m._engine_place_piece(id, r, c) === 1; }
    removePiece(id, recordUndo = true) { return this.m._engine_remove_piece(id, recordUndo ? 1 : 0) === 1; }
    canUndo() { return this.m._engine_can_undo() === 1; }
    undo() { return this.m._engine_undo() === 1; }

    hint() {
        return JSON.parse(this.m.UTF8ToString(this.m._engine_hint_json()));
    }

    autoSolve() {
        return JSON.parse(this.m.UTF8ToString(this.m._engine_auto_solve_json()));
    }

    getState() {
        return JSON.parse(this.m.UTF8ToString(this.m._engine_get_state_json()));
    }
}

// --- Confetti System ---
class ConfettiFX {
    constructor(canvas) {
        this.canvas = canvas;
        this.ctx = canvas.getContext('2d');
        this.particles = [];
        this.rafId = null;
        this.resize();
        window.addEventListener('resize', () => this.resize());
    }

    resize() {
        const dpr = window.devicePixelRatio || 1;
        this.canvas.width = window.innerWidth * dpr;
        this.canvas.height = window.innerHeight * dpr;
        this.canvas.style.width = `${window.innerWidth}px`;
        this.canvas.style.height = `${window.innerHeight}px`;
        this.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    }

    burst() {
        this.particles = [];
        const cx = window.innerWidth * 0.5;
        const cy = Math.min(window.innerHeight * 0.35, 280);
        for (let i = 0; i < 110; i++) {
            const angle = -Math.PI * 0.5 + (Math.random() - 0.5) * Math.PI * 1.4;
            const speed = 220 + Math.random() * 420;
            this.particles.push({
                x: cx + (Math.random() - 0.5) * 160,
                y: cy + (Math.random() - 0.5) * 40,
                vx: Math.cos(angle) * speed,
                vy: Math.sin(angle) * speed - 120,
                size: 7 + Math.random() * 6,
                rot: Math.random() * 360,
                vrot: (Math.random() - 0.5) * 420,
                color: PIECE_COLORS[1 + Math.floor(Math.random() * 9)],
                life: 1,
            });
        }
        if (!this.rafId) {
            this.lastTime = performance.now();
            this.tick(this.lastTime);
        }
    }

    clear() {
        this.particles = [];
        if (this.rafId) {
            cancelAnimationFrame(this.rafId);
            this.rafId = null;
        }
        this.ctx.clearRect(0, 0, window.innerWidth, window.innerHeight);
    }

    tick(now) {
        const dt = Math.min(0.05, (now - this.lastTime) / 1000);
        this.lastTime = now;
        this.ctx.clearRect(0, 0, window.innerWidth, window.innerHeight);

        let alive = 0;
        for (const p of this.particles) {
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.vy += 680 * dt;
            p.vx *= 0.992;
            p.rot += p.vrot * dt;
            if (p.y < window.innerHeight + 40) {
                alive++;
                this.ctx.save();
                this.ctx.translate(p.x, p.y);
                this.ctx.rotate((p.rot * Math.PI) / 180);
                this.ctx.fillStyle = p.color;
                this.ctx.fillRect(-p.size * 0.5, -p.size * 0.3, p.size, p.size * 0.6);
                this.ctx.restore();
            }
        }

        if (alive > 0) {
            this.rafId = requestAnimationFrame((t) => this.tick(t));
        } else {
            this.rafId = null;
            this.ctx.clearRect(0, 0, window.innerWidth, window.innerHeight);
        }
    }
}

// --- Main Application Controller ---
class GeniusSquareApp {
    constructor(engine) {
        this.engine = engine;
        this.sfx = new SoundFX();
        this.confetti = new ConfettiFX(document.getElementById('confettiCanvas'));

        // Settings
        this.lang = localStorage.getItem(STORAGE_LANG_KEY) || 'he';
        this.theme = localStorage.getItem(STORAGE_THEME_KEY) || 'wood';

        // Game state
        this.state = null;
        this.heldPieceId = -1;
        this.isDragging = false;
        this.dragPointerId = null;
        this.dragPointerType = 'mouse';
        this.dragStartPos = { x: 0, y: 0 };
        this.pointerPos = { x: -999, y: -999 };
        this.ghostTarget = null;
        this.animateBlockers = true;
        this.flashPieceId = -1;
        this.solvedByAutoSolver = false;

        // Timer
        this.elapsedSec = 0;
        this.timerRunning = false;
        this.timerLastTick = performance.now();
        this.winHandled = false;

        // Toast
        this.toastTimer = null;

        // Profiles & Global Leaderboard
        this.profiles = [];
        this.activeProfileName = 'Player1';
        this.profileModalDiff = 0;
        this.profileModalScope = 'local'; // 'local' | 'global'
        this.isStartupProfileModal = false;
        this.globalEntries = [];
        this.globalStatus = 'idle'; // 'idle' | 'loading' | 'ready' | 'unconfigured' | 'error'

        // Multiplayer & REST API Base URL
        const params = new URLSearchParams(window.location.search);
        this.relayUrl = params.get('server') || DEFAULT_RELAY_URL;
        this.apiBaseUrl = this.relayUrl
            .replace(/^wss:\/\//i, 'https://')
            .replace(/^ws:\/\//i, 'http://')
            .replace(/\/+$/, '');
        this.pendingInviteRoom = (params.get('room') || '').toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 4);
        this.ws = null;
        this.netRole = 'none'; // 'none' | 'host' | 'client'
        this.netState = 'disconnected'; // 'disconnected' | 'connecting' | 'waiting' | 'connected'
        this.roomCode = '';
        this.opponentName = 'Opponent';
        this.opponentGrid = Array.from({ length: BOARD_SIZE }, () => Array(BOARD_SIZE).fill(0));
        this.opponentFilled = 0;
        this.matchStarted = false;
        this.matchOutcome = 0; // 0 none, 1 local won, 2 opponent won
        this.opponentFinalTime = 0;
        this.mpError = '';
        this.coldStartTimer = null;
        this.isServerWaking = false;

        this.cacheDom();
        this.buildStaticGrids();
        this.loadProfiles();
        this.applyTheme();
        this.applyLanguage();
        this.bindEvents();

        // Start C++ engine
        this.engine.init();
        this.syncStateFromEngine();
        this.renderAll();

        // Timer interval
        setInterval(() => this.tickTimer(), 100);

        // Decide startup modal vs direct invite
        if (this.pendingInviteRoom.length === 4) {
            if (this.isOnlyDefaultProfile()) {
                this.openProfileModal(true);
            } else {
                this.openMultiplayerModal();
                this.dom.joinCodeInput.value = this.pendingInviteRoom;
                this.joinRoom(this.pendingInviteRoom);
            }
        } else {
            this.openProfileModal(true);
        }
    }

    t() {
        return I18N[this.lang] || I18N.he;
    }

    cacheDom() {
        const $ = (id) => document.getElementById(id);
        this.dom = {
            loadingOverlay: $('loadingOverlay'),
            floatingPiece: $('floatingPiece'),
            appTitle: $('appTitle'),
            appSubtitle: $('appSubtitle'),
            btnProfile: $('btnProfile'),
            lblProfileName: $('lblProfileName'),
            btnDifficulty: $('btnDifficulty'),
            lblDifficulty: $('lblDifficulty'),
            btnOnline: $('btnOnline'),
            onlineDot: $('onlineDot'),
            lblOnline: $('lblOnline'),
            btnInstallApp: $('btnInstallApp'),
            lblInstallApp: $('lblInstallApp'),
            // Mobile HUD & Menu Modal
            btnMobileMenu: $('btnMobileMenu'),
            lblMobileTimer: $('lblMobileTimer'),
            btnMobileDiff: $('btnMobileDiff'),
            lblMobileDiff: $('lblMobileDiff'),
            btnMobileLb: $('btnMobileLb'),
            btnMobileOnline: $('btnMobileOnline'),
            mobileOnlineDot: $('mobileOnlineDot'),
            lblMobileOnline: $('lblMobileOnline'),
            menuModal: $('menuModal'),
            menuModalTitle: $('menuModalTitle'),
            menuModalSub: $('menuModalSub'),
            btnCloseMenu: $('btnCloseMenu'),
            lblMenuPlayer: $('lblMenuPlayer'),
            lblMenuWins: $('lblMenuWins'),
            lblMenuBest: $('lblMenuBest'),
            lblMenuGameSection: $('lblMenuGameSection'),
            lblMenuSocialSection: $('lblMenuSocialSection'),
            lblMenuSettingsSection: $('lblMenuSettingsSection'),
            mBtnNewRoll: $('mBtnNewRoll'),
            mLblNewRoll: $('mLblNewRoll'),
            mBtnReset: $('mBtnReset'),
            mLblReset: $('mLblReset'),
            mBtnHint: $('mBtnHint'),
            mLblHint: $('mLblHint'),
            mBtnSolve: $('mBtnSolve'),
            mLblSolve: $('mLblSolve'),
            mBtnProfile: $('mBtnProfile'),
            mLblProfile: $('mLblProfile'),
            mBtnGlobalLb: $('mBtnGlobalLb'),
            mLblGlobalLb: $('mLblGlobalLb'),
            mBtnDifficulty: $('mBtnDifficulty'),
            mLblDiff: $('mLblDiff'),
            mBtnOnline: $('mBtnOnline'),
            mLblOnline: $('mLblOnline'),
            mBtnLang: $('mBtnLang'),
            mLblLang: $('mLblLang'),
            mBtnTheme: $('mBtnTheme'),
            mLblTheme: $('mLblTheme'),
            mBtnSound: $('mBtnSound'),
            mLblSound: $('mLblSound'),
            mBtnInstall: $('mBtnInstall'),
            mLblInstall: $('mLblInstall'),
            btnLang: $('btnLang'),
            btnTheme: $('btnTheme'),
            btnSound: $('btnSound'),
            statusToast: $('statusToast'),
            lblTimeTitle: $('lblTimeTitle'),
            lblTimer: $('lblTimer'),
            lblWinsTitle: $('lblWinsTitle'),
            lblWins: $('lblWins'),
            btnOpenGlobalLb: $('btnOpenGlobalLb'),
            lblBestTitle: $('lblBestTitle'),
            lblBest: $('lblBest'),
            boardFrame: $('boardFrame'),
            boardGrid: $('boardGrid'),
            winBanner: $('winBanner'),
            winEmoji: $('winEmoji'),
            winHeadline: $('winHeadline'),
            winSubtext: $('winSubtext'),
            btnWinPlayAgain: $('btnWinPlayAgain'),
            progressFill: $('progressFill'),
            progressText: $('progressText'),
            opponentCard: $('opponentCard'),
            opponentMiniGrid: $('opponentMiniGrid'),
            opponentNameLabel: $('opponentNameLabel'),
            opponentCountLabel: $('opponentCountLabel'),
            opponentBarFill: $('opponentBarFill'),
            pieceActionRow: document.querySelector('.piece-action-row'),
            btnRotate: $('btnRotate'),
            lblRotate: $('lblRotate'),
            btnFlip: $('btnFlip'),
            lblFlip: $('lblFlip'),
            btnCancelHold: $('btnCancelHold'),
            lblCancelHold: $('lblCancelHold'),
            btnUndo: $('btnUndo'),
            lblUndo: $('lblUndo'),
            btnNewRoll: $('btnNewRoll'),
            lblNewRoll: $('lblNewRoll'),
            btnClearBoard: $('btnClearBoard'),
            lblClearBoard: $('lblClearBoard'),
            btnHint: $('btnHint'),
            lblHint: $('lblHint'),
            btnSolve: $('btnSolve'),
            lblSolve: $('lblSolve'),
            lblTrayTitle: $('lblTrayTitle'),
            lblRestrictedHint: $('lblRestrictedHint'),
            pieceTray: $('pieceTray'),
            lblEngineBadge: $('lblEngineBadge'),
            lblFooterHint: $('lblFooterHint'),
            // Profile Modal
            profileModal: $('profileModal'),
            profileModalTitle: $('profileModalTitle'),
            profileModalSub: $('profileModalSub'),
            btnModalLang: $('btnModalLang'),
            btnCloseProfile: $('btnCloseProfile'),
            tabScopeGlobal: $('tabScopeGlobal'),
            tabScopeLocal: $('tabScopeLocal'),
            btnRefreshGlobal: $('btnRefreshGlobal'),
            profileDiffTabs: $('profileDiffTabs'),
            leaderboardList: $('leaderboardList'),
            newProfileForm: $('newProfileForm'),
            newProfileInput: $('newProfileInput'),
            btnAddProfile: $('btnAddProfile'),
            // Multiplayer Modal
            multiplayerModal: $('multiplayerModal'),
            mpModalTitle: $('mpModalTitle'),
            mpModalSub: $('mpModalSub'),
            btnCloseMp: $('btnCloseMp'),
            mpLobbyView: $('mpLobbyView'),
            btnCreateRoom: $('btnCreateRoom'),
            lblOrJoin: $('lblOrJoin'),
            joinRoomForm: $('joinRoomForm'),
            joinCodeInput: $('joinCodeInput'),
            btnJoinRoom: $('btnJoinRoom'),
            mpErrorText: $('mpErrorText'),
            mpRoomView: $('mpRoomView'),
            mpRoleBadge: $('mpRoleBadge'),
            mpRoomCodeDisplay: $('mpRoomCodeDisplay'),
            btnCopyCode: $('btnCopyCode'),
            btnShareLink: $('btnShareLink'),
            mpStatusBox: $('mpStatusBox'),
            mpHostControls: $('mpHostControls'),
            lblMpDiff: $('lblMpDiff'),
            mpHostDiffSelect: $('mpHostDiffSelect'),
            btnStartMatch: $('btnStartMatch'),
            btnLeaveRoom: $('btnLeaveRoom'),
        };
    }

    buildStaticGrids() {
        // Build 6x6 board cells once
        this.boardCells = [];
        this.dom.boardGrid.innerHTML = '';
        for (let r = 0; r < BOARD_SIZE; r++) {
            const rowArr = [];
            for (let c = 0; c < BOARD_SIZE; c++) {
                const cell = document.createElement('div');
                cell.className = `board-cell ${(r + c) % 2 === 1 ? 'odd' : 'even'}`;
                cell.dataset.r = String(r);
                cell.dataset.c = String(c);
                const slot = document.createElement('div');
                slot.className = 'cell-slot';
                cell.appendChild(slot);
                this.dom.boardGrid.appendChild(cell);
                rowArr.push({ cell, slot });
            }
            this.boardCells.push(rowArr);
        }

        // Build 6x6 opponent mini-grid once
        this.miniCells = [];
        this.dom.opponentMiniGrid.innerHTML = '';
        for (let r = 0; r < BOARD_SIZE; r++) {
            const rowArr = [];
            for (let c = 0; c < BOARD_SIZE; c++) {
                const mc = document.createElement('div');
                mc.className = 'mini-cell';
                this.dom.opponentMiniGrid.appendChild(mc);
                rowArr.push(mc);
            }
            this.miniCells.push(rowArr);
        }
    }

    bindEvents() {
        // Top Controls
        this.dom.btnProfile.addEventListener('click', () => {
            this.sfx.playRotate();
            this.openProfileModal(false, 'local');
        });
        this.dom.btnOpenGlobalLb.addEventListener('click', () => {
            this.sfx.playRotate();
            this.openProfileModal(false, 'global');
        });
        this.dom.btnDifficulty.addEventListener('click', () => this.cycleDifficulty());
        this.dom.btnOnline.addEventListener('click', () => {
            this.sfx.playRotate();
            this.openMultiplayerModal();
        });
        this.dom.btnLang.addEventListener('click', () => this.toggleLanguage());
        this.dom.btnModalLang.addEventListener('click', () => this.toggleLanguage());
        this.dom.btnTheme.addEventListener('click', () => this.toggleTheme());
        this.dom.btnSound.addEventListener('click', () => {
            this.sfx.toggleMute();
            this.updateSoundIcon();
        });

        // Mobile HUD & Menu Modal
        this.dom.btnMobileMenu.addEventListener('click', () => {
            this.sfx.playRotate();
            this.openMenuModal();
        });
        this.dom.btnMobileDiff.addEventListener('click', () => this.cycleDifficulty());
        this.dom.btnMobileLb.addEventListener('click', () => {
            this.sfx.playRotate();
            this.openProfileModal(false, 'global');
        });
        this.dom.btnMobileOnline.addEventListener('click', () => {
            this.sfx.playRotate();
            this.openMultiplayerModal();
        });
        this.dom.btnCloseMenu.addEventListener('click', () => this.closeMenuModal());
        this.dom.menuModal.addEventListener('click', (e) => {
            if (e.target === this.dom.menuModal) this.closeMenuModal();
        });
        this.dom.mBtnNewRoll.addEventListener('click', () => { this.closeMenuModal(); this.triggerNewRoll(); });
        this.dom.mBtnReset.addEventListener('click', () => { this.closeMenuModal(); this.resetBoardPieces(); });
        this.dom.mBtnHint.addEventListener('click', () => { this.closeMenuModal(); this.triggerHint(); });
        this.dom.mBtnSolve.addEventListener('click', () => { this.closeMenuModal(); this.triggerAutoSolve(); });
        this.dom.mBtnProfile.addEventListener('click', () => { this.closeMenuModal(); this.openProfileModal(false, 'local'); });
        this.dom.mBtnGlobalLb.addEventListener('click', () => { this.closeMenuModal(); this.openProfileModal(false, 'global'); });
        this.dom.mBtnDifficulty.addEventListener('click', () => { this.cycleDifficulty(); this.renderMenuModal(); });
        this.dom.mBtnOnline.addEventListener('click', () => { this.closeMenuModal(); this.openMultiplayerModal(); });
        this.dom.mBtnLang.addEventListener('click', () => { this.toggleLanguage(); this.renderMenuModal(); });
        this.dom.mBtnTheme.addEventListener('click', () => { this.toggleTheme(); this.renderMenuModal(); });
        this.dom.mBtnSound.addEventListener('click', () => {
            this.sfx.toggleMute();
            this.updateSoundIcon();
            this.renderMenuModal();
        });
        this.dom.mBtnInstall.addEventListener('click', () => {
            this.closeMenuModal();
            this.dom.btnInstallApp.click();
        });

        // PWA Install Prompt
        this.deferredInstallPrompt = null;
        window.addEventListener('beforeinstallprompt', (e) => {
            e.preventDefault();
            this.deferredInstallPrompt = e;
            this.dom.btnInstallApp.classList.remove('hidden');
            this.dom.mBtnInstall.classList.remove('hidden');
        });
        window.addEventListener('appinstalled', () => {
            this.deferredInstallPrompt = null;
            this.dom.btnInstallApp.classList.add('hidden');
            this.dom.mBtnInstall.classList.add('hidden');
            this.showToast(this.t().installDone, 'success', 3500);
        });
        this.dom.btnInstallApp.addEventListener('click', async () => {
            if (!this.deferredInstallPrompt) return;
            this.deferredInstallPrompt.prompt();
            try {
                await this.deferredInstallPrompt.userChoice;
            } catch {}
            this.deferredInstallPrompt = null;
            this.dom.btnInstallApp.classList.add('hidden');
        });

        // Game Action Buttons
        this.dom.btnRotate.addEventListener('click', () => this.rotateHeldPiece());
        this.dom.btnFlip.addEventListener('click', () => this.flipHeldPiece());
        this.dom.btnCancelHold.addEventListener('click', () => this.cancelHold());
        this.dom.btnUndo.addEventListener('click', () => this.performUndo());
        this.dom.btnNewRoll.addEventListener('click', () => this.triggerNewRoll());
        this.dom.btnWinPlayAgain.addEventListener('click', () => this.triggerNewRoll());
        this.dom.btnClearBoard.addEventListener('click', () => this.resetBoardPieces());
        this.dom.btnHint.addEventListener('click', () => this.triggerHint());
        this.dom.btnSolve.addEventListener('click', () => this.triggerAutoSolve());

        // Board Pointer Events
        this.dom.boardGrid.addEventListener('pointerdown', (e) => this.onBoardPointerDown(e));
        window.addEventListener('pointermove', (e) => this.onWindowPointerMove(e));
        window.addEventListener('pointerup', (e) => this.onWindowPointerUp(e));
        window.addEventListener('pointercancel', () => this.onWindowPointerCancel());
        window.addEventListener('contextmenu', (e) => {
            if (this.heldPieceId !== -1) {
                e.preventDefault();
                this.cancelHold();
            }
        });

        // Keyboard Shortcuts
        window.addEventListener('keydown', (e) => this.onKeyDown(e));

        // Profile Modal
        this.dom.btnCloseProfile.addEventListener('click', () => this.closeProfileModal());
        this.dom.tabScopeGlobal.addEventListener('click', () => {
            this.profileModalScope = 'global';
            this.renderProfileModal();
            this.fetchGlobalLeaderboard(this.profileModalDiff);
        });
        this.dom.tabScopeLocal.addEventListener('click', () => {
            this.profileModalScope = 'local';
            this.renderProfileModal();
        });
        this.dom.btnRefreshGlobal.addEventListener('click', () => {
            this.sfx.playRotate();
            this.fetchGlobalLeaderboard(this.profileModalDiff);
        });
        this.dom.profileModal.addEventListener('click', (e) => {
            if (e.target === this.dom.profileModal && !this.isStartupProfileModal) {
                this.closeProfileModal();
            }
        });
        this.dom.newProfileForm.addEventListener('submit', (e) => {
            e.preventDefault();
            const raw = this.dom.newProfileInput.value.trim();
            if (!raw) return;
            this.createOrSelectProfile(raw);
            this.dom.newProfileInput.value = '';
            this.closeProfileModal(true);
        });

        // Multiplayer Modal
        this.dom.btnCloseMp.addEventListener('click', () => this.closeMultiplayerModal());
        this.dom.multiplayerModal.addEventListener('click', (e) => {
            if (e.target === this.dom.multiplayerModal) {
                this.closeMultiplayerModal();
            }
        });
        this.dom.btnCreateRoom.addEventListener('click', () => this.createRoom());
        this.dom.joinCodeInput.addEventListener('input', () => {
            this.dom.joinCodeInput.value = this.dom.joinCodeInput.value.toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 4);
        });
        this.dom.joinRoomForm.addEventListener('submit', (e) => {
            e.preventDefault();
            const code = this.dom.joinCodeInput.value.trim().toUpperCase();
            if (code.length === 4) {
                this.joinRoom(code);
            }
        });
        this.dom.btnCopyCode.addEventListener('click', () => this.copyRoomCode());
        this.dom.btnShareLink.addEventListener('click', () => this.shareInviteLink());
        this.dom.mpHostDiffSelect.addEventListener('change', () => {
            const diff = parseInt(this.dom.mpHostDiffSelect.value, 10) || 0;
            this.engine.setDifficulty(diff);
            this.syncStateFromEngine();
            this.renderAll();
        });
        this.dom.btnStartMatch.addEventListener('click', () => this.startMultiplayerMatchAsHost());
        this.dom.btnLeaveRoom.addEventListener('click', () => {
            this.disconnectMultiplayer();
            this.sfx.playInvalid();
            this.renderMultiplayerModal();
            this.renderTopBar();
            this.renderControls();
            this.renderOpponentCard();
        });
    }

    // --- Engine State Sync ---
    syncStateFromEngine() {
        this.state = this.engine.getState();
    }

    isOnlineMatchActive() {
        return this.netState === 'connected' && this.matchStarted && this.matchOutcome === 0;
    }

    // --- Theme & Language ---
    applyTheme() {
        document.documentElement.setAttribute('data-theme', this.theme);
        localStorage.setItem(STORAGE_THEME_KEY, this.theme);
        this.dom.btnTheme.textContent = this.theme === 'wood' ? '🌙' : '🪵';
        const metaTheme = document.querySelector('meta[name="theme-color"]');
        if (metaTheme) {
            metaTheme.setAttribute('content', this.theme === 'wood' ? '#6d4c35' : '#0f172a');
        }
    }

    toggleTheme() {
        this.theme = this.theme === 'wood' ? 'slate' : 'wood';
        this.applyTheme();
        this.sfx.playRotate();
    }

    applyLanguage() {
        const isHeb = this.lang === 'he';
        document.documentElement.lang = isHeb ? 'he' : 'en';
        document.documentElement.dir = isHeb ? 'rtl' : 'ltr';
        localStorage.setItem(STORAGE_LANG_KEY, this.lang);

        const tr = this.t();
        document.title = isHeb ? 'הריבוע הגאוני | The Genius Square' : 'The Genius Square | C++ WebAssembly';
        this.dom.appTitle.textContent = tr.title;
        this.dom.appSubtitle.textContent = tr.subtitle;
        this.dom.btnLang.textContent = isHeb ? 'EN' : 'עברית';
        this.dom.btnModalLang.textContent = isHeb ? 'EN' : 'עברית';
        this.dom.lblTimeTitle.textContent = tr.time;
        this.dom.lblWinsTitle.textContent = tr.wins;
        this.dom.lblBestTitle.textContent = `${tr.best} 🏆`;
        this.dom.lblRotate.textContent = tr.rotate;
        this.dom.lblFlip.textContent = tr.flip;
        this.dom.lblCancelHold.textContent = tr.cancelHold;
        this.dom.lblUndo.textContent = tr.undo;
        this.dom.lblNewRoll.textContent = tr.newRoll;
        this.dom.btnWinPlayAgain.textContent = tr.playAgain;
        this.dom.lblClearBoard.textContent = tr.reset;
        this.dom.lblHint.textContent = tr.hint;
        this.dom.lblSolve.textContent = tr.solve;
        this.dom.lblRestrictedHint.textContent = tr.restrictedLegend;
        this.dom.lblEngineBadge.textContent = tr.engineBadge;
        this.dom.lblFooterHint.textContent = tr.footerHint;
        if (this.dom.lblInstallApp) {
            this.dom.lblInstallApp.textContent = tr.installApp;
        }

        // Menu modal labels
        this.dom.menuModalTitle.textContent = tr.menuTitle;
        this.dom.menuModalSub.textContent = tr.menuSub;
        this.dom.lblMenuGameSection.textContent = tr.menuGameSection;
        this.dom.lblMenuSocialSection.textContent = tr.menuSocialSection;
        this.dom.lblMenuSettingsSection.textContent = tr.menuSettingsSection;
        this.dom.mLblNewRoll.textContent = tr.newRoll;
        this.dom.mLblReset.textContent = tr.reset;
        this.dom.mLblHint.textContent = tr.hint;
        this.dom.mLblSolve.textContent = tr.solve;
        this.dom.mLblProfile.textContent = tr.menuSwitchPlayer;
        this.dom.mLblGlobalLb.textContent = tr.menuGlobalLb;
        this.dom.mLblOnline.textContent = tr.online;
        this.dom.mLblLang.textContent = isHeb ? 'English' : 'עברית';
        this.dom.mLblInstall.textContent = tr.menuInstall;

        // Profile modal labels
        this.dom.profileModalTitle.textContent = tr.profileTitle;
        this.dom.profileModalSub.textContent = tr.profileSub;
        this.dom.tabScopeGlobal.textContent = tr.scopeGlobal;
        this.dom.tabScopeLocal.textContent = tr.scopeLocal;
        this.dom.newProfileInput.placeholder = tr.profilePlaceholder;
        this.dom.btnAddProfile.textContent = tr.addPlayer;

        // Multiplayer modal labels
        this.dom.mpModalTitle.textContent = tr.mpTitle;
        this.dom.mpModalSub.textContent = tr.mpSub;
        this.dom.btnCreateRoom.textContent = tr.createRoom;
        this.dom.lblOrJoin.textContent = tr.orJoin;
        this.dom.btnJoinRoom.textContent = tr.joinRoom;
        this.dom.btnCopyCode.textContent = tr.copyCode;
        this.dom.btnShareLink.textContent = tr.shareLink;
        this.dom.lblMpDiff.textContent = tr.mpDiffLabel;
        this.dom.btnStartMatch.textContent = tr.startMatch;
        this.dom.btnLeaveRoom.textContent = tr.leaveRoom;

        // Populate host difficulty dropdown
        const currentDiff = this.state ? this.state.difficulty : 0;
        this.dom.mpHostDiffSelect.innerHTML = '';
        tr.diffs.forEach((name, idx) => {
            const opt = document.createElement('option');
            opt.value = String(idx);
            opt.textContent = `${name} — ${tr.diffRules[idx].split(':')[1]?.trim() || ''}`;
            if (idx === currentDiff) opt.selected = true;
            this.dom.mpHostDiffSelect.appendChild(opt);
        });

        this.updateSoundIcon();
        if (this.state) {
            this.renderAll();
        }
        if (!this.dom.menuModal.classList.contains('hidden')) {
            this.renderMenuModal();
        }
        if (!this.dom.profileModal.classList.contains('hidden')) {
            this.renderProfileModal();
        }
        if (!this.dom.multiplayerModal.classList.contains('hidden')) {
            this.renderMultiplayerModal();
        }
    }

    toggleLanguage() {
        this.lang = this.lang === 'he' ? 'en' : 'he';
        this.applyLanguage();
        this.sfx.playRotate();
    }

    updateSoundIcon() {
        this.dom.btnSound.textContent = this.sfx.muted ? '🔇' : '🔊';
    }

    // --- Toast ---
    showToast(message, variant = 'info', durationMs = 3400) {
        this.dom.statusToast.textContent = message;
        this.dom.statusToast.className = `status-toast ${variant}`;
        clearTimeout(this.toastTimer);
        this.toastTimer = setTimeout(() => {
            this.dom.statusToast.classList.add('hidden');
        }, durationMs);
    }

    // --- Timer ---
    resetTimer(start = true) {
        this.elapsedSec = 0;
        this.timerRunning = start;
        this.timerLastTick = performance.now();
        this.winHandled = false;
        this.renderStats();
    }

    tickTimer() {
        const now = performance.now();
        const dt = (now - this.timerLastTick) / 1000;
        this.timerLastTick = now;

        if (this.timerRunning && this.state && !this.state.solved && this.matchOutcome !== 2) {
            if (this.dom.profileModal.classList.contains('hidden') && this.dom.menuModal.classList.contains('hidden')) {
                this.elapsedSec += dt;
                const formatted = this.formatTime(this.elapsedSec);
                this.dom.lblTimer.textContent = formatted;
                this.dom.lblMobileTimer.textContent = formatted;
            }
        }
    }

    openMenuModal() {
        this.dom.menuModal.classList.remove('hidden');
        this.renderMenuModal();
    }

    closeMenuModal() {
        this.dom.menuModal.classList.add('hidden');
    }

    renderMenuModal() {
        if (!this.state) return;
        const tr = this.t();
        const profile = this.getActiveProfile();
        const d = this.state.difficulty;
        const onlineLocked = this.isOnlineMatchActive();

        this.dom.lblMenuPlayer.textContent = `👤 ${profile.name.replace(/_/g, ' ')}`;
        this.dom.lblMenuWins.textContent = tr.winsShort(profile.wins[d]);
        this.dom.lblMenuBest.textContent = tr.bestShort(this.formatTime(profile.bestTimeSec[d]));

        this.dom.mBtnDifficulty.dataset.diff = String(d);
        this.dom.mBtnDifficulty.disabled = onlineLocked;
        this.dom.mLblDiff.textContent = tr.diffs[d];
        this.dom.mBtnReset.disabled = this.state.filledCells === 0;
        this.dom.mBtnHint.disabled = this.state.solved || onlineLocked;
        this.dom.mBtnSolve.disabled = this.state.solved || onlineLocked;

        this.dom.mBtnTheme.innerHTML = `${this.theme === 'wood' ? '🌙' : '🪵'} <span>${this.theme === 'wood' ? tr.menuThemeDark : tr.menuThemeWood}</span>`;
        this.dom.mBtnSound.innerHTML = `${this.sfx.muted ? '🔇' : '🔊'} <span>${this.sfx.muted ? tr.menuSoundOff : tr.menuSoundOn}</span>`;
    }

    formatTime(sec) {
        if (sec < 0 || !Number.isFinite(sec)) return '--:--';
        const total = Math.floor(sec);
        const m = Math.floor(total / 60);
        const s = total % 60;
        return `${String(m).padStart(2, '0')}:${String(s).padStart(2, '0')}`;
    }

    // --- Profiles & Persistent Leaderboard (Compatible with C++ genius_square_profiles_v2) ---
    loadProfiles() {
        this.profiles = [];
        const raw = localStorage.getItem(STORAGE_PROFILES_KEY) || '';
        if (raw.trim()) {
            const lines = raw.split(/\r?\n/).filter((l) => l.trim().length > 0);
            if (lines.length > 0) {
                this.activeProfileName = lines[0].trim();
            }
            for (let i = 1; i < lines.length; i++) {
                const parts = lines[i].trim().split(/\s+/);
                if (parts.length >= 1) {
                    const p = {
                        name: parts[0],
                        wins: [0, 0, 0, 0, 0],
                        bestTimeSec: [-1, -1, -1, -1, -1],
                    };
                    for (let d = 0; d < 5; d++) {
                        const wi = 1 + d * 2;
                        const bi = 2 + d * 2;
                        if (bi < parts.length) {
                            const w = parseInt(parts[wi], 10);
                            const b = parseFloat(parts[bi]);
                            p.wins[d] = Number.isFinite(w) ? w : 0;
                            p.bestTimeSec[d] = Number.isFinite(b) ? b : -1;
                        }
                    }
                    this.profiles.push(p);
                }
            }
        }

        if (this.profiles.length === 0) {
            this.profiles.push({
                name: 'Player1',
                wins: [0, 0, 0, 0, 0],
                bestTimeSec: [-1, -1, -1, -1, -1],
            });
            this.activeProfileName = 'Player1';
            this.saveProfiles();
        } else if (!this.profiles.some((p) => p.name === this.activeProfileName)) {
            this.activeProfileName = this.profiles[0].name;
        }
    }

    saveProfiles() {
        const lines = [this.activeProfileName];
        for (const p of this.profiles) {
            const stats = [];
            for (let d = 0; d < 5; d++) {
                stats.push(`${p.wins[d]} ${p.bestTimeSec[d]}`);
            }
            lines.push(`${p.name} ${stats.join(' ')}`);
        }
        try {
            localStorage.setItem(STORAGE_PROFILES_KEY, lines.join('\n') + '\n');
        } catch {
            // ignore quota errors
        }
    }

    isOnlyDefaultProfile() {
        if (this.profiles.length !== 1) return false;
        const p = this.profiles[0];
        return p.name === 'Player1' && p.wins.every((w) => w === 0);
    }

    getActiveProfile() {
        return this.profiles.find((p) => p.name === this.activeProfileName) || this.profiles[0];
    }

    getSortedProfiles(diff) {
        return [...this.profiles].sort((a, b) => {
            const aHas = a.bestTimeSec[diff] >= 0;
            const bHas = b.bestTimeSec[diff] >= 0;
            if (aHas !== bHas) return aHas ? -1 : 1;
            if (aHas && Math.abs(a.bestTimeSec[diff] - b.bestTimeSec[diff]) > 0.01) {
                return a.bestTimeSec[diff] - b.bestTimeSec[diff];
            }
            return b.wins[diff] - a.wins[diff];
        });
    }

    createOrSelectProfile(rawName) {
        const clean = rawName.trim().replace(/\s+/g, '_').slice(0, 16);
        if (!clean) return;

        if (this.isOnlyDefaultProfile() && clean !== 'Player1') {
            this.profiles = [];
        }

        const existing = this.profiles.find((p) => p.name === clean);
        if (!existing) {
            this.profiles.push({
                name: clean,
                wins: [0, 0, 0, 0, 0],
                bestTimeSec: [-1, -1, -1, -1, -1],
            });
        }
        this.activeProfileName = clean;
        this.saveProfiles();
        this.registerPlayerCloud(clean);
        this.sendPlayerInfoIfConnected();
        this.sfx.playPlace();
        this.renderTopBar();
        this.renderStats();
    }

    selectProfileByName(name) {
        this.activeProfileName = name;
        this.saveProfiles();
        this.registerPlayerCloud(name);
        this.sendPlayerInfoIfConnected();
        this.sfx.playPlace();
        this.closeProfileModal(true);
        this.renderTopBar();
        this.renderStats();
    }

    // --- Cloud Leaderboard & Player Tracking API ---
    async registerPlayerCloud(rawName) {
        const displayName = rawName.replace(/_/g, ' ').trim();
        if (!displayName || displayName === 'Player1') return;
        try {
            await fetch(`${this.apiBaseUrl}/api/player`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ playerName: displayName }),
            });
        } catch {
            // Silent when offline or server waking up
        }
    }

    async submitScoreCloud(rawName, difficulty, solveTimeSec, mode) {
        const displayName = rawName.replace(/_/g, ' ').trim();
        if (!displayName || solveTimeSec < 1.0) return;
        try {
            await fetch(`${this.apiBaseUrl}/api/score`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({
                    playerName: displayName,
                    difficulty,
                    solveTimeSec: Number(solveTimeSec.toFixed(2)),
                    mode,
                }),
            });
        } catch {
            // Silent fallback: score is already saved locally
        }
    }

    async fetchGlobalLeaderboard(diff) {
        this.globalStatus = 'loading';
        this.renderProfileModal();
        try {
            const res = await fetch(`${this.apiBaseUrl}/api/leaderboard?difficulty=${diff}&limit=50`);
            if (!res.ok) throw new Error(`HTTP ${res.status}`);
            const data = await res.json();
            if (!data.ok) throw new Error(data.error || 'Error');
            if (data.dbConfigured === false) {
                this.globalEntries = [];
                this.globalStatus = 'unconfigured';
            } else {
                this.globalEntries = Array.isArray(data.entries) ? data.entries : [];
                this.globalStatus = 'ready';
            }
        } catch {
            this.globalEntries = [];
            this.globalStatus = 'error';
        }
        if (!this.dom.profileModal.classList.contains('hidden') && this.profileModalScope === 'global') {
            this.renderProfileModal();
        }
    }

    openProfileModal(isStartup = false, scope = 'local') {
        this.isStartupProfileModal = isStartup;
        this.profileModalDiff = this.state ? this.state.difficulty : 0;
        this.profileModalScope = isStartup ? 'local' : scope;
        this.dom.profileModal.classList.remove('hidden');
        this.renderProfileModal();
        if (this.profileModalScope === 'global') {
            this.fetchGlobalLeaderboard(this.profileModalDiff);
        }
        if (isStartup && this.isOnlyDefaultProfile()) {
            setTimeout(() => this.dom.newProfileInput.focus(), 80);
        }
    }

    closeProfileModal(force = false) {
        if (!force && this.isStartupProfileModal && this.isOnlyDefaultProfile()) {
            // Allow closing even as guest if user clicked X explicitly, just keep Player1
        }
        const wasStartup = this.isStartupProfileModal;
        this.isStartupProfileModal = false;
        this.dom.profileModal.classList.add('hidden');
        if (wasStartup && !this.timerRunning && !this.state.solved) {
            this.resetTimer(true);
        }

        // If user arrived via invite link ?room=ABCD, auto-join now
        if (wasStartup && this.pendingInviteRoom.length === 4) {
            const code = this.pendingInviteRoom;
            this.pendingInviteRoom = '';
            this.openMultiplayerModal();
            this.dom.joinCodeInput.value = code;
            this.joinRoom(code);
        }
    }

    renderProfileModal() {
        const tr = this.t();
        const diff = this.profileModalDiff;
        const isGlobal = this.profileModalScope === 'global';

        this.dom.tabScopeGlobal.classList.toggle('active', isGlobal);
        this.dom.tabScopeLocal.classList.toggle('active', !isGlobal);
        this.dom.btnRefreshGlobal.classList.toggle('hidden', !isGlobal);
        this.dom.newProfileForm.classList.toggle('hidden', isGlobal);

        // Difficulty tabs
        this.dom.profileDiffTabs.innerHTML = '';
        tr.diffs.forEach((name, idx) => {
            const btn = document.createElement('button');
            btn.type = 'button';
            btn.className = `diff-tab ${idx === diff ? 'active' : ''}`;
            btn.textContent = name;
            btn.addEventListener('click', () => {
                this.profileModalDiff = idx;
                this.renderProfileModal();
                if (this.profileModalScope === 'global') {
                    this.fetchGlobalLeaderboard(idx);
                }
            });
            this.dom.profileDiffTabs.appendChild(btn);
        });

        this.dom.leaderboardList.innerHTML = '';

        if (isGlobal) {
            if (this.globalStatus === 'loading') {
                this.dom.leaderboardList.innerHTML = `<div class="lb-empty">${tr.globalLoading}</div>`;
                return;
            }
            if (this.globalStatus === 'unconfigured') {
                this.dom.leaderboardList.innerHTML = `<div class="lb-empty">${tr.globalNotConfigured}</div>`;
                return;
            }
            if (this.globalStatus === 'error') {
                this.dom.leaderboardList.innerHTML = `<div class="lb-empty">${tr.globalError}</div>`;
                return;
            }
            if (this.globalEntries.length === 0) {
                this.dom.leaderboardList.innerHTML = `<div class="lb-empty">${tr.globalEmpty}</div>`;
                return;
            }

            const currentDisplay = this.activeProfileName.replace(/_/g, ' ').trim().toLowerCase();
            this.globalEntries.forEach((entry, idx) => {
                const isMe = String(entry.player_name || '').trim().toLowerCase() === currentDisplay;
                const row = document.createElement('div');
                row.className = `lb-row ${isMe ? 'active' : ''}`;
                row.style.cursor = 'default';

                const best = Number(entry.best_time_sec);
                const rankClass = idx < 3 ? `r${idx + 1}` : '';
                const medal = idx === 0 ? '🥇' : idx === 1 ? '🥈' : idx === 2 ? '🥉' : `#${idx + 1}`;

                const left = document.createElement('div');
                left.className = 'lb-left';
                left.innerHTML = `<span class="lb-rank ${rankClass}">${medal}</span><span class="lb-name"></span>`;
                left.querySelector('.lb-name').textContent = entry.player_name;

                const stats = document.createElement('div');
                stats.className = 'lb-stats';
                stats.textContent = `${tr.winsShort(entry.wins || 0)}  |  ${tr.bestShort(this.formatTime(best))}`;

                row.appendChild(left);
                row.appendChild(stats);
                this.dom.leaderboardList.appendChild(row);
            });
            return;
        }

        // Local device profiles
        const sorted = this.getSortedProfiles(diff);
        sorted.forEach((p, idx) => {
            const row = document.createElement('div');
            row.className = `lb-row ${p.name === this.activeProfileName ? 'active' : ''}`;

            const best = p.bestTimeSec[diff];
            const rankClass = best >= 0 && idx < 3 ? `r${idx + 1}` : '';
            const medal = best >= 0 ? (idx === 0 ? '🥇' : idx === 1 ? '🥈' : idx === 2 ? '🥉' : `#${idx + 1}`) : `#${idx + 1}`;

            const left = document.createElement('div');
            left.className = 'lb-left';
            left.innerHTML = `<span class="lb-rank ${rankClass}">${medal}</span><span class="lb-name"></span>`;
            left.querySelector('.lb-name').textContent = p.name.replace(/_/g, ' ');

            const stats = document.createElement('div');
            stats.className = 'lb-stats';
            stats.textContent = `${tr.winsShort(p.wins[diff])}  |  ${tr.bestShort(this.formatTime(best))}`;

            row.appendChild(left);
            row.appendChild(stats);
            row.addEventListener('click', () => this.selectProfileByName(p.name));
            this.dom.leaderboardList.appendChild(row);
        });
    }

    // --- Game Actions ---
    cycleDifficulty() {
        if (this.isOnlineMatchActive()) {
            this.showToast(this.t().onlineLocked, 'warning');
            this.sfx.playInvalid();
            return;
        }
        const next = (this.state.difficulty + 1) % 5;
        this.engine.setDifficulty(next);
        this.heldPieceId = -1;
        this.hideFloatingPiece();
        this.solvedByAutoSolver = false;
        this.confetti.clear();
        this.syncStateFromEngine();
        this.resetTimer(true);
        this.dom.mpHostDiffSelect.value = String(next);
        this.sfx.playRotate();
        this.showToast(this.t().diffRules[next], 'info', 4200);
        this.renderAll();
    }

    triggerNewRoll() {
        if (this.netState === 'connected') {
            if (this.netRole === 'host') {
                this.startMultiplayerMatchAsHost();
            } else {
                this.showToast(this.t().hostOnlyRoll, 'warning');
                this.sfx.playInvalid();
            }
            return;
        }

        this.engine.rollDice();
        this.heldPieceId = -1;
        this.hideFloatingPiece();
        this.solvedByAutoSolver = false;
        this.animateBlockers = true;
        this.flashPieceId = -1;
        this.confetti.clear();
        this.syncStateFromEngine();
        this.resetTimer(true);
        this.sfx.playRoll();
        this.renderAll();
    }

    resetBoardPieces() {
        if (this.state.filledCells === 0 && this.heldPieceId === -1) return;
        this.engine.clearPieces();
        this.heldPieceId = -1;
        this.tappedSamePiece = false;
        this.hideFloatingPiece();
        this.clearGhost();
        this.solvedByAutoSolver = false;
        this.winHandled = false;
        this.confetti.clear();
        this.syncStateFromEngine();
        if (!this.timerRunning && this.matchOutcome !== 2) {
            this.timerRunning = true;
        }
        this.sendBoardUpdateIfConnected();
        this.sfx.playInvalid();
        this.renderAll();
    }

    performUndo() {
        if (!this.engine.canUndo()) return;
        this.engine.undo();
        this.heldPieceId = -1;
        this.hideFloatingPiece();
        this.solvedByAutoSolver = false;
        this.syncStateFromEngine();
        this.sendBoardUpdateIfConnected();
        this.sfx.playRotate();
        this.renderAll();
    }

    rotateHeldPiece() {
        if (this.heldPieceId === -1) return;
        this.engine.rotatePiece(this.heldPieceId);
        this.syncStateFromEngine();
        this.sfx.playRotate();
        this.renderTray();
        if (this.isFloatingVisible()) {
            this.renderFloatingPiece();
            this.updateGhostAtPointer(this.pointerPos.x, this.pointerPos.y);
        }
    }

    flipHeldPiece() {
        if (this.heldPieceId === -1) return;
        this.engine.flipPiece(this.heldPieceId);
        this.syncStateFromEngine();
        this.sfx.playRotate();
        this.renderTray();
        if (this.isFloatingVisible()) {
            this.renderFloatingPiece();
            this.updateGhostAtPointer(this.pointerPos.x, this.pointerPos.y);
        }
    }

    cancelHold() {
        if (this.heldPieceId === -1) return;
        this.heldPieceId = -1;
        this.isDragging = false;
        this.dragPointerId = null;
        this.hideFloatingPiece();
        this.clearGhost();
        this.sfx.playInvalid();
        this.renderTray();
        this.renderControls();
    }

    triggerHint() {
        if (this.isOnlineMatchActive()) {
            this.showToast(this.t().onlineLocked, 'warning');
            this.sfx.playInvalid();
            return;
        }
        if (this.state.solved) return;

        this.heldPieceId = -1;
        this.hideFloatingPiece();
        this.clearGhost();

        const res = this.engine.hint();
        if (!res.ok) {
            this.triggerBoardShake();
            this.sfx.playInvalid();
            this.showToast(this.t().hintNone, 'warning');
            return;
        }

        this.flashPieceId = res.pieceId;
        this.syncStateFromEngine();
        this.sfx.playPlace();
        this.showToast(this.t().hintPlaced(res.pieceId, res.elapsedMs.toFixed(3)), 'info', 4000);
        this.checkWinState();
        this.renderAll();
    }

    triggerAutoSolve() {
        if (this.isOnlineMatchActive()) {
            this.showToast(this.t().onlineLocked, 'warning');
            this.sfx.playInvalid();
            return;
        }
        if (this.state.solved) return;

        this.heldPieceId = -1;
        this.hideFloatingPiece();
        this.clearGhost();

        const res = this.engine.autoSolve();
        if (!res.ok) {
            this.triggerBoardShake();
            this.sfx.playInvalid();
            this.showToast(this.t().solveNone, 'warning');
            return;
        }

        this.solvedByAutoSolver = true;
        this.timerRunning = false;
        this.winHandled = true;
        this.syncStateFromEngine();
        this.sfx.playWin();
        this.showToast(this.t().solveDone(res.elapsedMs.toFixed(3)), 'success', 5500);
        this.renderAll();
    }

    triggerBoardShake() {
        this.dom.boardFrame.classList.remove('shake');
        void this.dom.boardFrame.offsetWidth;
        this.dom.boardFrame.classList.add('shake');
    }

    checkWinState() {
        if (!this.state.solved || this.winHandled) return;
        this.timerRunning = false;
        this.winHandled = true;

        if (!this.solvedByAutoSolver) {
            this.sfx.playWin();
            this.confetti.burst();

            if (this.netState === 'connected' && this.matchStarted && this.matchOutcome === 0) {
                this.matchOutcome = 1;
                this.sendRawJson({ type: 'MATCH_WON', time: Number(this.elapsedSec.toFixed(2)) });
            }

            const profile = this.getActiveProfile();
            const d = this.state.difficulty;
            profile.wins[d]++;
            if (profile.bestTimeSec[d] < 0 || this.elapsedSec < profile.bestTimeSec[d]) {
                profile.bestTimeSec[d] = this.elapsedSec;
            }
            this.saveProfiles();
            const mode = (this.netState === 'connected' && this.matchStarted) ? 'online' : 'solo';
            this.submitScoreCloud(profile.name, d, Math.max(1.0, this.elapsedSec), mode);
        }
    }

    // --- Hybrid Mouse + Touch Interaction ---
    getPieceObj(id) {
        return this.state.pieces[id - 1];
    }

    getPieceBounds(piece) {
        let maxR = 0;
        let maxC = 0;
        for (const [r, c] of piece.cells) {
            if (r > maxR) maxR = r;
            if (c > maxC) maxC = c;
        }
        return { rows: maxR + 1, cols: maxC + 1 };
    }

    getCellSizePx() {
        const rect = this.boardCells[0][0].cell.getBoundingClientRect();
        return rect.width || 60;
    }

    onTrayPiecePointerDown(e, pieceId) {
        if (e.button === 2) return;
        const piece = this.getPieceObj(pieceId);
        if (!piece || piece.placed) return;

        e.preventDefault();
        this.sfx.ensureContext();

        this.tappedSamePiece = (this.heldPieceId === pieceId && !this.isDragging);
        this.dragStartedFromBoard = false;
        this.heldPieceId = pieceId;
        this.isDragging = true;
        this.dragPointerId = e.pointerId;
        this.dragPointerType = e.pointerType || 'mouse';
        this.dragStartPos = { x: e.clientX, y: e.clientY };
        this.pointerPos = { x: e.clientX, y: e.clientY };

        this.sfx.playRotate();
        this.renderTray();
        this.renderControls();
    }

    findBestTapPlacement(pieceId, tappedR, tappedC) {
        const piece = this.getPieceObj(pieceId);
        const { rows, cols } = this.getPieceBounds(piece);

        let tr = tappedR - Math.floor(rows / 2);
        let tc = tappedC - Math.floor(cols / 2);
        if (tr < 0) tr = 0;
        if (tc < 0) tc = 0;
        if (tr + rows > BOARD_SIZE) tr = BOARD_SIZE - rows;
        if (tc + cols > BOARD_SIZE) tc = BOARD_SIZE - cols;

        if (this.engine.checkPlacement(pieceId, tr, tc) === PlacementError.None) {
            return { r: tr, c: tc };
        }

        // Smart snap: find a valid placement where one of the piece's cells covers the exact tapped cell
        let best = null;
        let bestDist = Infinity;
        for (const [dr, dc] of piece.cells) {
            const candR = tappedR - dr;
            const candC = tappedC - dc;
            if (this.engine.checkPlacement(pieceId, candR, candC) === PlacementError.None) {
                const centerR = candR + (rows - 1) * 0.5;
                const centerC = candC + (cols - 1) * 0.5;
                const d = Math.hypot(centerR - tappedR, centerC - tappedC);
                if (d < bestDist) {
                    bestDist = d;
                    best = { r: candR, c: candC };
                }
            }
        }
        return best || { r: tr, c: tc };
    }

    onBoardPointerDown(e) {
        if (e.button === 2) return;
        this.sfx.ensureContext();

        const cellEl = e.target.closest('.board-cell');
        if (!cellEl) return;
        const r = parseInt(cellEl.dataset.r, 10);
        const c = parseInt(cellEl.dataset.c, 10);

        // Case 1: Holding a piece (tap/click-to-place mode) -> place directly with a single tap!
        if (this.heldPieceId !== -1 && !this.isDragging) {
            e.preventDefault();
            let target = this.ghostTarget;
            if (!target || e.pointerType === 'touch') {
                target = this.findBestTapPlacement(this.heldPieceId, r, c);
            }
            this.attemptPlaceHeldPiece(target.r, target.c, true);
            return;
        }

        // Case 2: Not holding a piece -> pick up an already-placed piece from the board
        const val = this.state.grid[r][c];
        if (val >= 1 && val <= 9) {
            e.preventDefault();
            this.engine.removePiece(val, true);
            this.syncStateFromEngine();
            this.sendBoardUpdateIfConnected();

            this.tappedSamePiece = false;
            this.dragStartedFromBoard = true;
            this.heldPieceId = val;
            this.isDragging = true;
            this.dragPointerId = e.pointerId;
            this.dragPointerType = e.pointerType || 'mouse';
            this.dragStartPos = { x: e.clientX, y: e.clientY };
            this.pointerPos = { x: e.clientX, y: e.clientY };

            this.sfx.playRotate();
            this.renderAll();
            if (this.dragPointerType === 'mouse') {
                this.renderFloatingPiece();
                this.positionFloatingPiece(e.clientX, e.clientY);
                this.updateGhostAtPointer(e.clientX, e.clientY);
            }
        }
    }

    onWindowPointerMove(e) {
        this.pointerPos = { x: e.clientX, y: e.clientY };
        if (this.heldPieceId === -1) return;

        if (this.isDragging) {
            if (this.dragPointerId !== null && e.pointerId !== this.dragPointerId) return;
            const dist = Math.hypot(e.clientX - this.dragStartPos.x, e.clientY - this.dragStartPos.y);
            const dragThreshold = (this.dragPointerType === 'touch') ? 18 : 8;
            if (!this.isFloatingVisible() && dist >= dragThreshold) {
                this.renderFloatingPiece();
            }
            if (this.isFloatingVisible()) {
                this.positionFloatingPiece(e.clientX, e.clientY);
                this.updateGhostAtPointer(e.clientX, e.clientY);
            }
        } else if (e.pointerType === 'mouse') {
            // Click-hold mode on desktop: show floating piece only when hovering over the board
            const target = this.computeBoardTarget(e.clientX, e.clientY, false);
            if (target && target.overBoard) {
                if (!this.isFloatingVisible()) {
                    this.renderFloatingPiece();
                }
                this.positionFloatingPiece(e.clientX, e.clientY);
                this.updateGhostAtPointer(e.clientX, e.clientY);
            } else {
                this.hideFloatingPiece();
                this.clearGhost();
                this.ghostTarget = null;
            }
        }
    }

    onWindowPointerUp(e) {
        if (!this.isDragging || this.heldPieceId === -1) return;
        if (this.dragPointerId !== null && e.pointerId !== this.dragPointerId) return;

        const dist = Math.hypot(e.clientX - this.dragStartPos.x, e.clientY - this.dragStartPos.y);
        const wasTouchDrag = (this.dragPointerType === 'touch');
        const tapThreshold = wasTouchDrag ? 18 : 10;

        // Compute drop target BEFORE clearing isDragging so touchLiftY matches the live ghost preview 1:1
        const target = (dist >= tapThreshold)
            ? this.computeBoardTarget(e.clientX, e.clientY, wasTouchDrag)
            : null;

        this.isDragging = false;
        this.dragPointerId = null;

        // Short tap/click -> if removed from board or tapping same tray piece, automatically deselect!
        if (dist < tapThreshold) {
            if (this.dragStartedFromBoard || this.tappedSamePiece) {
                this.dragStartedFromBoard = false;
                this.tappedSamePiece = false;
                this.heldPieceId = -1;
                this.hideFloatingPiece();
                this.clearGhost();
                this.renderTray();
                this.renderControls();
                return;
            }
            if (wasTouchDrag) {
                this.hideFloatingPiece();
                this.clearGhost();
            }
            this.renderTray();
            this.renderControls();
            return;
        }

        const fromBoard = this.dragStartedFromBoard;
        this.dragStartedFromBoard = false;

        // Drag release -> place at exact ghost target if over board
        if (target && target.overBoard) {
            this.attemptPlaceHeldPiece(target.r, target.c, false);
        } else if (!fromBoard && wasTouchDrag && dist < 48) {
            // Slight finger slip inside tray -> keep selected for effortless tap-to-place
            this.hideFloatingPiece();
            this.clearGhost();
            this.renderTray();
            this.renderControls();
        } else {
            this.heldPieceId = -1;
            this.hideFloatingPiece();
            this.clearGhost();
            this.renderTray();
            this.renderControls();
        }
    }

    onWindowPointerCancel() {
        if (this.isDragging) {
            this.isDragging = false;
            this.dragPointerId = null;
            this.hideFloatingPiece();
            this.clearGhost();
        }
    }

    computeBoardTarget(clientX, clientY, forceTouchLift = null) {
        if (this.heldPieceId === -1) return null;
        const piece = this.getPieceObj(this.heldPieceId);
        const { rows, cols } = this.getPieceBounds(piece);
        const gridRect = this.dom.boardGrid.getBoundingClientRect();
        const firstCellRect = this.boardCells[0][0].cell.getBoundingClientRect();
        const cellSize = firstCellRect.width || 60;

        // Lift piece slightly above finger on touch drag so user sees where it lands
        const useTouchLift = (forceTouchLift !== null)
            ? forceTouchLift
            : (this.dragPointerType === 'touch' && this.isDragging);
        const touchLiftY = useTouchLift ? Math.max(46, cellSize * 0.9) : 0;
        const effX = clientX;
        const effY = clientY - touchLiftY;

        const topLeftX = effX - (cols * cellSize) * 0.5;
        const topLeftY = effY - (rows * cellSize) * 0.5;

        const targetC = Math.round((topLeftX - firstCellRect.left) / cellSize);
        const targetR = Math.round((topLeftY - firstCellRect.top) / cellSize);

        const margin = cellSize * 0.85;
        const overBoard = (
            effX >= gridRect.left - margin &&
            effX <= gridRect.right + margin &&
            effY >= gridRect.top - margin &&
            effY <= gridRect.bottom + margin
        );

        return { r: targetR, c: targetC, overBoard };
    }

    updateGhostAtPointer(clientX, clientY) {
        this.clearGhost();
        const target = this.computeBoardTarget(clientX, clientY);
        if (!target || !target.overBoard) {
            this.ghostTarget = null;
            return;
        }
        this.ghostTarget = { r: target.r, c: target.c };

        const piece = this.getPieceObj(this.heldPieceId);
        const err = this.engine.checkPlacement(this.heldPieceId, target.r, target.c);
        const cls = err === PlacementError.None ? 'ghost-valid' : 'ghost-invalid';

        for (const [dr, dc] of piece.cells) {
            const br = target.r + dr;
            const bc = target.c + dc;
            if (br >= 0 && br < BOARD_SIZE && bc >= 0 && bc < BOARD_SIZE) {
                this.boardCells[br][bc].cell.classList.add(cls);
            }
        }

        // Highlight conflicting orthogonally adjacent restricted pieces
        if (piece.restricted) {
            const dirs = [[-1, 0], [1, 0], [0, -1], [0, 1]];
            for (const [dr, dc] of piece.cells) {
                const br = target.r + dr;
                const bc = target.c + dc;
                for (const [nrOff, ncOff] of dirs) {
                    const nr = br + nrOff;
                    const nc = bc + ncOff;
                    if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE) {
                        const nVal = this.state.grid[nr][nc];
                        if (nVal >= 1 && nVal <= 9 && nVal !== this.heldPieceId && this.getPieceObj(nVal).restricted) {
                            this.boardCells[nr][nc].cell.classList.add('forbidden-neighbor');
                        }
                    }
                }
            }
        }
    }

    clearGhost() {
        for (let r = 0; r < BOARD_SIZE; r++) {
            for (let c = 0; c < BOARD_SIZE; c++) {
                this.boardCells[r][c].cell.classList.remove('ghost-valid', 'ghost-invalid', 'forbidden-neighbor');
            }
        }
    }

    attemptPlaceHeldPiece(targetR, targetC, keepSelectedOnError = false) {
        if (this.heldPieceId === -1) return;
        const pid = this.heldPieceId;
        const err = this.engine.checkPlacement(pid, targetR, targetC);

        if (err === PlacementError.None && this.engine.placePiece(pid, targetR, targetC)) {
            this.flashPieceId = pid;
            this.heldPieceId = -1;
            this.tappedSamePiece = false;
            this.hideFloatingPiece();
            this.clearGhost();
            this.syncStateFromEngine();
            this.sendBoardUpdateIfConnected();
            this.sfx.playPlace();
            this.checkWinState();
            this.renderAll();
            return;
        }

        // Invalid placement feedback
        this.triggerBoardShake();
        this.sfx.playInvalid();
        const tr = this.t();
        if (err === PlacementError.AdjacencyRuleViolated) {
            this.showToast(tr.errAdjacency, 'warning');
        } else if (err === PlacementError.CellOccupied) {
            this.showToast(tr.errOccupied, 'warning');
        } else {
            this.showToast(tr.errBounds, 'warning');
        }

        if (!keepSelectedOnError) {
            this.heldPieceId = -1;
            this.hideFloatingPiece();
            this.clearGhost();
        }
        this.renderTray();
        this.renderControls();
    }

    isFloatingVisible() {
        return !this.dom.floatingPiece.classList.contains('hidden');
    }

    hideFloatingPiece() {
        this.dom.floatingPiece.classList.add('hidden');
    }

    renderFloatingPiece() {
        if (this.heldPieceId === -1) {
            this.hideFloatingPiece();
            return;
        }
        const piece = this.getPieceObj(this.heldPieceId);
        const { rows, cols } = this.getPieceBounds(piece);
        const cellSize = this.getCellSizePx();

        const el = this.dom.floatingPiece;
        el.innerHTML = '';
        el.style.gridTemplateColumns = `repeat(${cols}, ${cellSize - 4}px)`;
        el.style.gridTemplateRows = `repeat(${rows}, ${cellSize - 4}px)`;

        const map = new Set(piece.cells.map(([r, c]) => `${r},${c}`));
        for (let r = 0; r < rows; r++) {
            for (let c = 0; c < cols; c++) {
                const slot = document.createElement('div');
                if (map.has(`${r},${c}`)) {
                    const blk = document.createElement('div');
                    blk.className = `piece-block ${piece.restricted ? 'restricted' : ''}`;
                    blk.style.setProperty('--block-color', PIECE_COLORS[piece.id]);
                    slot.appendChild(blk);
                }
                el.appendChild(slot);
            }
        }
        el.classList.remove('hidden');
        this.positionFloatingPiece(this.pointerPos.x, this.pointerPos.y);
    }

    positionFloatingPiece(clientX, clientY) {
        if (this.heldPieceId === -1 || !this.isFloatingVisible()) return;
        const piece = this.getPieceObj(this.heldPieceId);
        const { rows, cols } = this.getPieceBounds(piece);
        const cellSize = this.getCellSizePx();
        const touchLiftY = (this.dragPointerType === 'touch' && this.isDragging) ? Math.max(46, cellSize * 0.9) : 0;

        const w = cols * cellSize;
        const h = rows * cellSize;
        const x = clientX - w * 0.5;
        const y = clientY - touchLiftY - h * 0.5;
        this.dom.floatingPiece.style.transform = `translate3d(${x}px, ${y}px, 0)`;
    }

    // --- Keyboard Shortcuts ---
    onKeyDown(e) {
        const tag = (document.activeElement && document.activeElement.tagName) || '';
        if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT') {
            if (e.key === 'Escape') {
                document.activeElement.blur();
            }
            return;
        }

        if (!this.dom.menuModal.classList.contains('hidden')) {
            this.renderMenuModal();
        }
        if (!this.dom.profileModal.classList.contains('hidden')) {
            if (e.key === 'Escape') this.closeProfileModal();
            return;
        }
        if (!this.dom.multiplayerModal.classList.contains('hidden')) {
            if (e.key === 'Escape') this.closeMultiplayerModal();
            return;
        }

        const key = e.key.toLowerCase();
        if (key === 'r' || e.code === 'KeyR') { e.preventDefault(); this.rotateHeldPiece(); }
        else if (key === 'f' || e.code === 'KeyF') { e.preventDefault(); this.flipHeldPiece(); }
        else if (key === 'z' || e.code === 'KeyZ') { e.preventDefault(); this.performUndo(); }
        else if (key === 'h' || e.code === 'KeyH') { e.preventDefault(); this.triggerHint(); }
        else if (key === 's' || e.code === 'KeyS') { e.preventDefault(); this.triggerAutoSolve(); }
        else if (key === 'c' || e.code === 'KeyC') { e.preventDefault(); this.resetBoardPieces(); }
        else if (e.code === 'Space') { e.preventDefault(); this.triggerNewRoll(); }
        else if (key === 'd' || e.code === 'KeyD') { e.preventDefault(); this.cycleDifficulty(); }
        else if (key === 'l' || e.code === 'KeyL') { e.preventDefault(); this.toggleLanguage(); }
        else if (key === 't' || e.code === 'KeyT') { e.preventDefault(); this.toggleTheme(); }
        else if (key === 'u' || e.code === 'KeyU') { e.preventDefault(); this.openProfileModal(false); }
        else if (key === 'm' || e.code === 'KeyM') { e.preventDefault(); this.openMultiplayerModal(); }
        else if (e.key === 'Escape') { this.cancelHold(); }
    }

    // --- Multiplayer (WebSocket Relay Protocol) ---
    openMultiplayerModal() {
        this.dom.multiplayerModal.classList.remove('hidden');
        this.renderMultiplayerModal();
    }

    closeMultiplayerModal() {
        this.dom.multiplayerModal.classList.add('hidden');
    }

    connectAndSend(initialPayload) {
        const savedRole = this.netRole;
        this.disconnectMultiplayer();
        this.netRole = savedRole;
        this.netState = 'connecting';
        this.mpError = '';
        this.isServerWaking = false;

        this.renderMultiplayerModal();
        this.renderTopBar();

        clearTimeout(this.coldStartTimer);
        this.coldStartTimer = setTimeout(() => {
            if (this.netState === 'connecting') {
                this.isServerWaking = true;
                this.renderMultiplayerModal();
            }
        }, 3000);

        try {
            this.ws = new WebSocket(this.relayUrl);
        } catch {
            this.mpError = this.t().mpConnError;
            this.netState = 'disconnected';
            this.netRole = 'none';
            this.renderMultiplayerModal();
            return;
        }

        this.ws.onopen = () => {
            clearTimeout(this.coldStartTimer);
            this.isServerWaking = false;
            this.sendRawJson(initialPayload);
        };

        this.ws.onmessage = (evt) => {
            let msg;
            try {
                msg = JSON.parse(evt.data);
            } catch {
                return;
            }
            this.handleServerMessage(msg);
        };

        this.ws.onerror = () => {
            clearTimeout(this.coldStartTimer);
            this.mpError = this.t().mpConnError;
            this.netState = 'disconnected';
            this.netRole = 'none';
            this.renderMultiplayerModal();
            this.renderTopBar();
        };

        this.ws.onclose = () => {
            clearTimeout(this.coldStartTimer);
            const wasConnected = this.netState !== 'disconnected';
            this.ws = null;
            this.netState = 'disconnected';
            this.netRole = 'none';
            this.matchStarted = false;
            if (wasConnected) {
                this.renderMultiplayerModal();
                this.renderTopBar();
                this.renderControls();
                this.renderOpponentCard();
            }
        };
    }

    disconnectMultiplayer() {
        clearTimeout(this.coldStartTimer);
        this.isServerWaking = false;
        if (this.ws) {
            this.ws.onclose = null;
            this.ws.onerror = null;
            this.ws.onmessage = null;
            try { this.ws.close(1000, 'Leave room'); } catch {}
            this.ws = null;
        }
        this.netRole = 'none';
        this.netState = 'disconnected';
        this.roomCode = '';
        this.opponentName = 'Opponent';
        this.matchStarted = false;
        this.matchOutcome = 0;
        this.resetOpponentGrid();
    }

    resetOpponentGrid() {
        this.opponentGrid = Array.from({ length: BOARD_SIZE }, () => Array(BOARD_SIZE).fill(0));
        this.opponentFilled = 0;
    }

    sendRawJson(obj) {
        if (this.ws && this.ws.readyState === WebSocket.OPEN) {
            this.ws.send(JSON.stringify(obj));
        }
    }

    sendPlayerInfoIfConnected() {
        if (this.netState === 'connected') {
            this.sendRawJson({ type: 'PLAYER_INFO', name: this.activeProfileName });
        }
    }

    sendBoardUpdateIfConnected() {
        if (this.netState === 'connected') {
            this.sendRawJson({ type: 'BOARD_UPDATE', cells: this.state.cellsCsv });
        }
    }

    createRoom() {
        this.netRole = 'host';
        this.matchStarted = false;
        this.matchOutcome = 0;
        this.sfx.playRotate();
        this.connectAndSend({ type: 'CREATE_ROOM' });
    }

    joinRoom(code) {
        this.netRole = 'client';
        this.matchStarted = false;
        this.matchOutcome = 0;
        this.sfx.playRotate();
        this.connectAndSend({ type: 'JOIN_ROOM', roomCode: code.toUpperCase() });
    }

    startMultiplayerMatchAsHost() {
        if (this.netState !== 'connected' || this.netRole !== 'host') return;
        const diff = parseInt(this.dom.mpHostDiffSelect.value, 10) || 0;
        this.engine.setDifficulty(diff);
        this.engine.rollDice();
        this.heldPieceId = -1;
        this.hideFloatingPiece();
        this.solvedByAutoSolver = false;
        this.animateBlockers = true;
        this.confetti.clear();
        this.resetOpponentGrid();
        this.matchStarted = true;
        this.matchOutcome = 0;

        this.syncStateFromEngine();
        this.resetTimer(true);
        this.closeMultiplayerModal();

        this.sendRawJson({
            type: 'START_MATCH',
            blockers: this.state.blockersCsv,
            difficulty: this.state.difficulty,
        });
        this.sendBoardUpdateIfConnected();
        this.sfx.playRoll();
        this.renderAll();
    }

    handleServerMessage(msg) {
        const tr = this.t();
        switch (msg.type) {
            case 'ROOM_CREATED':
                this.roomCode = msg.roomCode || '';
                this.netState = 'waiting';
                this.mpError = '';
                this.renderMultiplayerModal();
                this.renderTopBar();
                break;

            case 'JOINED_ROOM':
                this.roomCode = msg.roomCode || '';
                this.netState = 'connected';
                this.mpError = '';
                this.sendPlayerInfoIfConnected();
                this.sfx.playPlace();
                this.renderMultiplayerModal();
                this.renderTopBar();
                break;

            case 'OPPONENT_JOINED':
                this.netState = 'connected';
                this.mpError = '';
                this.sendPlayerInfoIfConnected();
                this.sfx.playPlace();
                this.renderMultiplayerModal();
                this.renderTopBar();
                break;

            case 'OPPONENT_LEFT':
                this.mpError = tr.mpOpponentLeft;
                this.disconnectMultiplayer();
                this.showToast(tr.mpOpponentLeft, 'warning', 4500);
                this.renderAll();
                this.renderMultiplayerModal();
                break;

            case 'ERROR': {
                const raw = (msg.message || '').toLowerCase();
                if (raw.includes('not found')) this.mpError = tr.mpNotFound;
                else if (raw.includes('full')) this.mpError = tr.mpFull;
                else this.mpError = msg.message || tr.mpConnError;
                this.disconnectMultiplayer();
                this.sfx.playInvalid();
                this.renderMultiplayerModal();
                this.renderTopBar();
                break;
            }

            case 'PLAYER_INFO':
                if (msg.name) {
                    this.opponentName = String(msg.name).replace(/_/g, ' ');
                    this.renderMultiplayerModal();
                    this.renderOpponentCard();
                }
                break;

            case 'START_MATCH':
                if (typeof msg.difficulty === 'number' && msg.difficulty >= 0 && msg.difficulty <= 4) {
                    this.engine.setDifficulty(msg.difficulty);
                }
                this.engine.setBlockers(msg.blockers || '');
                this.heldPieceId = -1;
                this.hideFloatingPiece();
                this.solvedByAutoSolver = false;
                this.animateBlockers = true;
                this.confetti.clear();
                this.resetOpponentGrid();
                this.matchStarted = true;
                this.matchOutcome = 0;

                this.syncStateFromEngine();
                this.resetTimer(true);
                this.closeMultiplayerModal();
                this.sendBoardUpdateIfConnected();
                this.sfx.playRoll();
                this.renderAll();
                break;

            case 'BOARD_UPDATE':
                if (typeof msg.cells === 'string') {
                    const vals = msg.cells.split(',').map((n) => parseInt(n, 10) || 0);
                    let filled = 0;
                    for (let idx = 0; idx < BOARD_SIZE * BOARD_SIZE && idx < vals.length; idx++) {
                        const v = vals[idx];
                        this.opponentGrid[Math.floor(idx / BOARD_SIZE)][idx % BOARD_SIZE] = v;
                        if (v >= 1) filled++;
                    }
                    this.opponentFilled = filled;
                    this.renderOpponentCard();
                }
                break;

            case 'MATCH_WON':
                if (this.matchStarted && this.matchOutcome === 0) {
                    this.opponentFinalTime = Number(msg.time) || 0;
                    this.opponentFilled = TARGET_CELLS;
                    this.matchOutcome = 2;
                    this.timerRunning = false;
                    this.sfx.playInvalid();
                    this.renderOpponentCard();
                    this.renderWinBanner();
                    this.renderControls();
                }
                break;
        }
    }

    getInviteUrl() {
        const url = new URL(window.location.href);
        url.searchParams.set('room', this.roomCode);
        return url.toString();
    }

    async copyRoomCode() {
        if (!this.roomCode) return;
        try {
            await navigator.clipboard.writeText(this.roomCode);
            this.showToast(this.t().copiedCode, 'success', 2400);
            this.sfx.playPlace();
        } catch {
            this.showToast(this.roomCode, 'info', 3000);
        }
    }

    async shareInviteLink() {
        if (!this.roomCode) return;
        const inviteUrl = this.getInviteUrl();
        const tr = this.t();

        if (navigator.share) {
            try {
                await navigator.share({
                    title: tr.shareTitle,
                    text: tr.shareText(this.roomCode),
                    url: inviteUrl,
                });
                return;
            } catch {
                // Fallback to clipboard if user cancelled or share failed
            }
        }
        try {
            await navigator.clipboard.writeText(inviteUrl);
            this.showToast(tr.copiedLink, 'success', 3200);
            this.sfx.playPlace();
        } catch {
            prompt(tr.shareLink, inviteUrl);
        }
    }

    // --- Rendering ---
    renderAll() {
        this.renderTopBar();
        this.renderStats();
        this.renderBoard();
        this.renderProgress();
        this.renderControls();
        this.renderTray();
        this.renderOpponentCard();
        this.renderWinBanner();
    }

    renderTopBar() {
        const tr = this.t();
        const profile = this.getActiveProfile();
        this.dom.lblProfileName.textContent = profile.name.replace(/_/g, ' ');

        const diff = this.state.difficulty;
        this.dom.lblDifficulty.textContent = tr.diffs[diff];
        this.dom.btnDifficulty.dataset.diff = String(diff);
        this.dom.btnDifficulty.disabled = this.isOnlineMatchActive();
        this.dom.lblMobileDiff.textContent = tr.diffs[diff];
        this.dom.btnMobileDiff.dataset.diff = String(diff);
        this.dom.btnMobileDiff.disabled = this.isOnlineMatchActive();

        this.dom.btnOnline.classList.remove('connected', 'waiting');
        this.dom.btnMobileOnline.classList.remove('connected', 'waiting');
        if (this.netState === 'connected') {
            this.dom.btnOnline.classList.add('connected');
            this.dom.btnMobileOnline.classList.add('connected');
            this.dom.lblOnline.textContent = tr.onlineInRoom(this.roomCode);
            this.dom.lblMobileOnline.textContent = this.roomCode;
        } else if (this.netState === 'waiting' || this.netState === 'connecting') {
            this.dom.btnOnline.classList.add('waiting');
            this.dom.btnMobileOnline.classList.add('waiting');
            this.dom.lblOnline.textContent = this.roomCode ? tr.onlineInRoom(this.roomCode) : tr.online;
            this.dom.lblMobileOnline.textContent = this.roomCode || tr.online;
        } else {
            this.dom.lblOnline.textContent = tr.online;
            this.dom.lblMobileOnline.textContent = tr.online;
        }
    }

    renderStats() {
        const profile = this.getActiveProfile();
        const d = this.state.difficulty;
        const formatted = this.formatTime(this.elapsedSec);
        this.dom.lblTimer.textContent = formatted;
        this.dom.lblMobileTimer.textContent = formatted;
        this.dom.lblTimer.classList.toggle('solved', this.state.solved);
        this.dom.lblWins.textContent = String(profile.wins[d]);
        this.dom.lblBest.textContent = this.formatTime(profile.bestTimeSec[d]);
    }

    renderBoard() {
        let blockerIdx = 0;
        for (let r = 0; r < BOARD_SIZE; r++) {
            for (let c = 0; c < BOARD_SIZE; c++) {
                const { slot } = this.boardCells[r][c];
                const val = this.state.grid[r][c];
                slot.innerHTML = '';

                if (val === -1) {
                    const peg = document.createElement('div');
                    peg.className = `blocker-peg ${this.animateBlockers ? 'drop-in' : ''}`;
                    if (this.animateBlockers) {
                        peg.style.animationDelay = `${blockerIdx * 35}ms`;
                    }
                    blockerIdx++;
                    slot.appendChild(peg);
                } else if (val >= 1 && val <= 9) {
                    const piece = this.getPieceObj(val);
                    const blk = document.createElement('div');
                    blk.className = `piece-block ${piece.restricted ? 'restricted' : ''} ${val === this.flashPieceId ? 'flash' : ''}`;
                    blk.style.setProperty('--block-color', PIECE_COLORS[val]);
                    slot.appendChild(blk);
                }
            }
        }
        this.animateBlockers = false;
        this.flashPieceId = -1;
    }

    renderProgress() {
        const filled = this.state.filledCells;
        const pct = Math.min(100, (filled / TARGET_CELLS) * 100);
        this.dom.progressFill.style.width = `${pct}%`;
        this.dom.progressFill.classList.toggle('complete', this.state.solved);
        this.dom.progressText.textContent = this.t().progress(filled);
    }

    renderControls() {
        const hasHeld = this.heldPieceId !== -1;
        const hasPlaced = this.state.filledCells > 0;
        const onlineLocked = this.isOnlineMatchActive();
        const solved = this.state.solved;

        this.dom.btnRotate.disabled = !hasHeld;
        this.dom.btnFlip.disabled = !hasHeld;
        this.dom.btnCancelHold.classList.toggle('hidden', !hasHeld);
        this.dom.btnClearBoard.classList.toggle('hidden', hasHeld);
        this.dom.btnClearBoard.disabled = !hasPlaced;
        this.dom.boardGrid.classList.toggle('has-selection', hasHeld);
        this.dom.btnUndo.disabled = !this.state.canUndo;
        this.dom.btnHint.disabled = solved || onlineLocked;
        this.dom.btnSolve.disabled = solved || onlineLocked;
    }

    renderTray() {
        const tr = this.t();
        const remaining = this.state.pieces.filter((p) => !p.placed).length;
        this.dom.lblTrayTitle.textContent = tr.trayTitle(remaining);
        this.dom.lblRestrictedHint.classList.toggle('hidden', this.state.difficulty === 0);

        this.dom.pieceTray.innerHTML = '';
        for (const piece of this.state.pieces) {
            const item = document.createElement('div');
            item.className = 'tray-item';
            if (piece.placed) item.classList.add('placed');
            if (piece.restricted) item.classList.add('restricted');
            if (piece.id === this.heldPieceId) item.classList.add('selected');

            const label = document.createElement('span');
            label.className = 'tray-item-label';
            label.textContent = `${piece.id} · ${piece.name}${piece.restricted ? ' ◆' : ''}`;
            item.appendChild(label);

            const { rows, cols } = this.getPieceBounds(piece);
            const grid = document.createElement('div');
            grid.className = 'tray-piece-grid';
            grid.style.gridTemplateColumns = `repeat(${cols}, var(--tray-cell))`;
            grid.style.gridTemplateRows = `repeat(${rows}, var(--tray-cell))`;

            const map = new Set(piece.cells.map(([r, c]) => `${r},${c}`));
            for (let r = 0; r < rows; r++) {
                for (let c = 0; c < cols; c++) {
                    const cellDiv = document.createElement('div');
                    cellDiv.className = 'tray-piece-cell';
                    if (map.has(`${r},${c}`)) {
                        const blk = document.createElement('div');
                        blk.className = `piece-block ${piece.restricted ? 'restricted' : ''}`;
                        blk.style.setProperty('--block-color', PIECE_COLORS[piece.id]);
                        cellDiv.appendChild(blk);
                    }
                    grid.appendChild(cellDiv);
                }
            }
            item.appendChild(grid);

            if (!piece.placed) {
                item.addEventListener('pointerdown', (e) => this.onTrayPiecePointerDown(e, piece.id));
            }
            this.dom.pieceTray.appendChild(item);
        }
    }

    renderOpponentCard() {
        const show = this.netState === 'connected' && this.matchStarted;
        this.dom.opponentCard.classList.toggle('hidden', !show);
        if (!show) return;

        this.dom.opponentNameLabel.textContent = this.t().rivalLabel(this.opponentName);
        this.dom.opponentCountLabel.textContent = `${this.opponentFilled} / ${TARGET_CELLS}`;
        this.dom.opponentBarFill.style.width = `${Math.min(100, (this.opponentFilled / TARGET_CELLS) * 100)}%`;

        for (let r = 0; r < BOARD_SIZE; r++) {
            for (let c = 0; c < BOARD_SIZE; c++) {
                const mc = this.miniCells[r][c];
                const val = this.opponentGrid[r][c];
                mc.className = 'mini-cell';
                mc.style.background = '';
                if (val === -1) {
                    mc.classList.add('blocker');
                } else if (val >= 1 && val <= 9) {
                    mc.style.background = PIECE_COLORS[val];
                }
            }
        }
    }

    renderWinBanner() {
        const tr = this.t();
        const show = this.state.solved || this.matchOutcome === 2;
        this.dom.winBanner.classList.toggle('hidden', !show);
        if (!show) return;

        this.dom.winBanner.classList.remove('algo', 'lost');
        if (this.matchOutcome === 2) {
            this.dom.winBanner.classList.add('lost');
            this.dom.winEmoji.textContent = '⏱️';
            this.dom.winHeadline.textContent = tr.winLostTitle;
            this.dom.winSubtext.textContent = tr.winSubLost(this.opponentName, this.opponentFinalTime);
        } else if (this.solvedByAutoSolver) {
            this.dom.winBanner.classList.add('algo');
            this.dom.winEmoji.textContent = '⚡';
            this.dom.winHeadline.textContent = tr.winAlgoTitle;
            this.dom.winSubtext.textContent = tr.winSubAlgo;
        } else if (this.matchOutcome === 1) {
            this.dom.winEmoji.textContent = '🏆';
            this.dom.winHeadline.textContent = tr.winOnlineTitle;
            this.dom.winSubtext.textContent = tr.winSubPersonal(this.formatTime(this.elapsedSec));
        } else {
            this.dom.winEmoji.textContent = '🎉';
            this.dom.winHeadline.textContent = tr.winTitle;
            this.dom.winSubtext.textContent = tr.winSubPersonal(this.formatTime(this.elapsedSec));
        }

        // Only show "New Roll" button in win banner if solo or online Host
        const canRoll = this.netState !== 'connected' || this.netRole === 'host';
        this.dom.btnWinPlayAgain.classList.toggle('hidden', !canRoll);
    }

    renderMultiplayerModal() {
        const tr = this.t();
        const inRoom = this.netState !== 'disconnected';
        this.dom.mpLobbyView.classList.toggle('hidden', inRoom);
        this.dom.mpRoomView.classList.toggle('hidden', !inRoom);

        if (!inRoom) {
            this.dom.mpErrorText.textContent = this.mpError;
            this.dom.mpErrorText.classList.toggle('hidden', !this.mpError);
            return;
        }

        const isHost = this.netRole === 'host';
        this.dom.mpRoleBadge.textContent = isHost ? tr.roleHost : tr.roleGuest;
        this.dom.mpRoomCodeDisplay.textContent = this.roomCode || '....';

        const hasCode = this.roomCode.length === 4;
        this.dom.btnCopyCode.disabled = !hasCode;
        this.dom.btnShareLink.disabled = !hasCode;

        this.dom.mpStatusBox.className = 'mp-status-box';
        this.dom.mpHostControls.classList.add('hidden');

        if (this.netState === 'connecting') {
            this.dom.mpStatusBox.classList.add('waiting');
            this.dom.mpStatusBox.textContent = this.isServerWaking ? tr.mpWaking : tr.mpConnecting;
        } else if (this.netState === 'waiting') {
            this.dom.mpStatusBox.classList.add('waiting');
            this.dom.mpStatusBox.textContent = tr.mpWaiting;
        } else if (this.netState === 'connected') {
            this.dom.mpStatusBox.classList.add('ready');
            if (isHost) {
                this.dom.mpStatusBox.textContent = tr.mpHostReady(this.opponentName);
                this.dom.mpHostControls.classList.remove('hidden');
                this.dom.mpHostDiffSelect.value = String(this.state.difficulty);
            } else {
                this.dom.mpStatusBox.textContent = this.matchStarted ? tr.mpMatchActive : tr.mpGuestWaiting;
            }
        }
    }
}

// --- Bootstrap ---
async function boot() {
    try {
        const wasmModule = await window.GeniusSquareEngine();
        const engine = new WasmEngine(wasmModule);
        window.geniusApp = new GeniusSquareApp(engine);

        const overlay = document.getElementById('loadingOverlay');
        overlay.classList.add('fade-out');
        setTimeout(() => overlay.remove(), 350);
    } catch (err) {
        console.error('Failed to load C++ WebAssembly engine:', err);
        const sub = document.getElementById('loadingSubtitle');
        if (sub) {
            sub.textContent = 'שגיאה בטעינת מנוע WebAssembly — נסי לרענן את הדף.';
        }
    }
}

// Register PWA Service Worker
if ('serviceWorker' in navigator && (location.protocol === 'https:' || location.hostname === 'localhost' || location.hostname === '127.0.0.1')) {
    window.addEventListener('load', () => {
        navigator.serviceWorker.register('./sw.js').catch((err) => {
            console.warn('SW registration skipped:', err);
        });
    });
}

boot();
