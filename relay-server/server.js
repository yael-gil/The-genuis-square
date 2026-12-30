// relay-server/server.js
// Combined HTTP REST API (Global Leaderboard + Player Tracking via Supabase)
// and WebSocket Relay Server (Real-Time 1v1 Multiplayer) on a single port.

const fs = require('fs');
const path = require('path');
const http = require('http');
const { WebSocketServer } = require('ws');

// Load local relay-server/.env if present (never overrides existing Render/OS env vars)
const envPath = path.join(__dirname, '.env');
if (fs.existsSync(envPath)) {
    for (const line of fs.readFileSync(envPath, 'utf8').split(/\r?\n/)) {
        const trimmed = line.trim();
        if (!trimmed || trimmed.startsWith('#')) continue;
        const eq = trimmed.indexOf('=');
        if (eq === -1) continue;
        const key = trimmed.slice(0, eq).trim();
        const val = trimmed.slice(eq + 1).trim().replace(/^["']|["']$/g, '');
        if (key && !(key in process.env)) {
            process.env[key] = val;
        }
    }
}

const PORT = process.env.PORT || 8080;
const SUPABASE_URL = (process.env.SUPABASE_URL || '').replace(/\/+$/, '');
const SUPABASE_KEY = process.env.SUPABASE_SECRET_KEY || process.env.SUPABASE_SERVICE_ROLE_KEY || process.env.SUPABASE_KEY || '';
const DB_CONFIGURED = Boolean(SUPABASE_URL && SUPABASE_KEY);

// --- Supabase REST Helper (supports both new sb_secret_* keys and legacy JWT service_role keys) ---
function buildSupabaseHeaders(extra = {}) {
    const headers = {
        apikey: SUPABASE_KEY,
        'Content-Type': 'application/json',
        ...extra,
    };
    if (SUPABASE_KEY.startsWith('eyJ')) {
        headers.Authorization = `Bearer ${SUPABASE_KEY}`;
    }
    return headers;
}

async function supabaseFetch(path, options = {}) {
    const url = `${SUPABASE_URL}/rest/v1/${path}`;
    const res = await fetch(url, {
        ...options,
        headers: buildSupabaseHeaders(options.headers || {}),
    });
    const text = await res.text();
    let data = null;
    try {
        data = text ? JSON.parse(text) : null;
    } catch {
        data = text;
    }
    if (!res.ok) {
        const msg = (data && (data.message || data.error || data.hint)) || `Supabase HTTP ${res.status}`;
        throw new Error(msg);
    }
    return data;
}

function sanitizePlayerName(raw) {
    if (typeof raw !== 'string') return '';
    return raw.trim().replace(/\s+/g, ' ').slice(0, 24);
}

async function upsertPlayer(playerName, incrementWin = false) {
    const encoded = encodeURIComponent(playerName);
    const existing = await supabaseFetch(`players?player_name=eq.${encoded}&select=player_name,total_wins`);
    const nowIso = new Date().toISOString();

    if (Array.isArray(existing) && existing.length > 0) {
        const nextWins = (existing[0].total_wins || 0) + (incrementWin ? 1 : 0);
        await supabaseFetch(`players?player_name=eq.${encoded}`, {
            method: 'PATCH',
            body: JSON.stringify({
                total_wins: nextWins,
                last_seen_at: nowIso,
            }),
        });
    } else {
        await supabaseFetch('players', {
            method: 'POST',
            headers: { Prefer: 'resolution=ignore-duplicates' },
            body: JSON.stringify({
                player_name: playerName,
                total_wins: incrementWin ? 1 : 0,
                last_seen_at: nowIso,
            }),
        });
    }
}

async function recordScore(playerName, difficulty, solveTimeSec, mode) {
    await upsertPlayer(playerName, true);

    const encoded = encodeURIComponent(playerName);
    const nowIso = new Date().toISOString();
    const roundedTime = Number(solveTimeSec.toFixed(2));

    // Update or insert aggregated leaderboard row
    const existing = await supabaseFetch(
        `leaderboard_scores?player_name=eq.${encoded}&difficulty=eq.${difficulty}&select=id,wins,best_time_sec`
    );

    let savedEntry;
    if (Array.isArray(existing) && existing.length > 0) {
        const row = existing[0];
        const nextWins = (row.wins || 0) + 1;
        const prevBest = Number(row.best_time_sec);
        const nextBest = (Number.isFinite(prevBest) && prevBest > 0)
            ? Math.min(prevBest, roundedTime)
            : roundedTime;

        const updated = await supabaseFetch(`leaderboard_scores?id=eq.${row.id}`, {
            method: 'PATCH',
            headers: { Prefer: 'return=representation' },
            body: JSON.stringify({
                wins: nextWins,
                best_time_sec: nextBest,
                updated_at: nowIso,
            }),
        });
        savedEntry = Array.isArray(updated) ? updated[0] : null;
    } else {
        const inserted = await supabaseFetch('leaderboard_scores', {
            method: 'POST',
            headers: { Prefer: 'return=representation' },
            body: JSON.stringify({
                player_name: playerName,
                difficulty,
                wins: 1,
                best_time_sec: roundedTime,
                updated_at: nowIso,
            }),
        });
        savedEntry = Array.isArray(inserted) ? inserted[0] : null;
    }

    // Log individual match history row
    await supabaseFetch('match_history', {
        method: 'POST',
        body: JSON.stringify({
            player_name: playerName,
            difficulty,
            solve_time_sec: roundedTime,
            mode,
            played_at: nowIso,
        }),
    });

    return savedEntry;
}

async function fetchLeaderboard(difficulty, limit = 50) {
    const safeLimit = Math.max(1, Math.min(100, limit));
    const rows = await supabaseFetch(
        `leaderboard_scores?difficulty=eq.${difficulty}&select=player_name,difficulty,wins,best_time_sec,updated_at&order=best_time_sec.asc,wins.desc&limit=${safeLimit}`
    );
    return Array.isArray(rows) ? rows : [];
}

// --- HTTP Server (CORS + REST API) ---
function sendHttpJson(res, statusCode, obj) {
    const body = JSON.stringify(obj);
    res.writeHead(statusCode, {
        'Content-Type': 'application/json; charset=utf-8',
        'Access-Control-Allow-Origin': '*',
        'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
        'Access-Control-Allow-Headers': 'Content-Type',
        'Cache-Control': 'no-store',
    });
    res.end(body);
}

function readJsonBody(req, maxBytes = 8192) {
    return new Promise((resolve, reject) => {
        let raw = '';
        req.on('data', (chunk) => {
            raw += chunk;
            if (raw.length > maxBytes) {
                reject(new Error('Payload too large'));
                req.destroy();
            }
        });
        req.on('end', () => {
            try {
                resolve(raw ? JSON.parse(raw) : {});
            } catch {
                reject(new Error('Invalid JSON'));
            }
        });
        req.on('error', reject);
    });
}

const server = http.createServer(async (req, res) => {
    if (req.method === 'OPTIONS') {
        res.writeHead(204, {
            'Access-Control-Allow-Origin': '*',
            'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
            'Access-Control-Allow-Headers': 'Content-Type',
        });
        res.end();
        return;
    }

    const url = new URL(req.url, `http://${req.headers.host || 'localhost'}`);

    if (req.method === 'GET' && (url.pathname === '/' || url.pathname === '/health')) {
        sendHttpJson(res, 200, {
            ok: true,
            service: 'genius-square-relay',
            dbConfigured: DB_CONFIGURED,
            activeRooms: rooms.size,
        });
        return;
    }

    if (req.method === 'GET' && url.pathname === '/api/leaderboard') {
        const diff = parseInt(url.searchParams.get('difficulty') || '0', 10);
        const limit = parseInt(url.searchParams.get('limit') || '50', 10);
        if (!Number.isInteger(diff) || diff < 0 || diff > 4) {
            sendHttpJson(res, 400, { ok: false, error: 'Invalid difficulty (expected 0..4)' });
            return;
        }
        if (!DB_CONFIGURED) {
            sendHttpJson(res, 200, { ok: true, dbConfigured: false, difficulty: diff, entries: [] });
            return;
        }
        try {
            const entries = await fetchLeaderboard(diff, Number.isFinite(limit) ? limit : 50);
            sendHttpJson(res, 200, { ok: true, dbConfigured: true, difficulty: diff, entries });
        } catch (err) {
            console.error('Leaderboard fetch error:', err.message);
            sendHttpJson(res, 502, { ok: false, error: 'Database query failed' });
        }
        return;
    }

    if (req.method === 'POST' && url.pathname === '/api/player') {
        if (!DB_CONFIGURED) {
            sendHttpJson(res, 200, { ok: true, dbConfigured: false });
            return;
        }
        try {
            const body = await readJsonBody(req);
            const playerName = sanitizePlayerName(body.playerName);
            if (!playerName) {
                sendHttpJson(res, 400, { ok: false, error: 'Invalid playerName' });
                return;
            }
            await upsertPlayer(playerName, false);
            sendHttpJson(res, 200, { ok: true, dbConfigured: true });
        } catch (err) {
            console.error('Player register error:', err.message);
            sendHttpJson(res, 500, { ok: false, error: 'Failed to save player' });
        }
        return;
    }

    if (req.method === 'POST' && url.pathname === '/api/score') {
        if (!DB_CONFIGURED) {
            sendHttpJson(res, 200, { ok: true, dbConfigured: false });
            return;
        }
        try {
            const body = await readJsonBody(req);
            const playerName = sanitizePlayerName(body.playerName);
            const difficulty = Number(body.difficulty);
            const solveTimeSec = Number(body.solveTimeSec);
            const mode = body.mode === 'online' ? 'online' : 'solo';

            if (!playerName) {
                sendHttpJson(res, 400, { ok: false, error: 'Invalid playerName' });
                return;
            }
            if (!Number.isInteger(difficulty) || difficulty < 0 || difficulty > 4) {
                sendHttpJson(res, 400, { ok: false, error: 'Invalid difficulty' });
                return;
            }
            if (!Number.isFinite(solveTimeSec) || solveTimeSec < 1.0 || solveTimeSec > 86400.0) {
                sendHttpJson(res, 400, { ok: false, error: 'Invalid solveTimeSec' });
                return;
            }

            const entry = await recordScore(playerName, difficulty, solveTimeSec, mode);
            sendHttpJson(res, 200, { ok: true, dbConfigured: true, entry });
        } catch (err) {
            console.error('Score save error:', err.message);
            sendHttpJson(res, 500, { ok: false, error: 'Failed to save score' });
        }
        return;
    }

    sendHttpJson(res, 404, { ok: false, error: 'Not found' });
});

// --- WebSocket 1v1 Multiplayer Relay ---
const wss = new WebSocketServer({ server });

// Map of roomCode -> { host: ws, client: ws }
const rooms = new Map();

function generateRoomCode() {
    const chars = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
    let code = '';
    do {
        code = '';
        for (let i = 0; i < 4; i++) {
            code += chars.charAt(Math.floor(Math.random() * chars.length));
        }
    } while (rooms.has(code));
    return code;
}

function sendJson(ws, obj) {
    if (ws && ws.readyState === 1) {
        ws.send(JSON.stringify(obj));
    }
}

wss.on('connection', (ws) => {
    ws.roomCode = null;
    ws.role = null;

    ws.on('message', (raw) => {
        let msg;
        try {
            msg = JSON.parse(raw.toString());
        } catch {
            return;
        }

        // 1. Host creates a new room
        if (msg.type === 'CREATE_ROOM') {
            const code = generateRoomCode();
            rooms.set(code, { host: ws, client: null });
            ws.roomCode = code;
            ws.role = 'host';
            sendJson(ws, { type: 'ROOM_CREATED', roomCode: code });
            console.log(`Room created: ${code}`);
            return;
        }

        // 2. Client joins an existing room by 4-char code
        if (msg.type === 'JOIN_ROOM') {
            const code = (msg.roomCode || '').toUpperCase().trim();
            const room = rooms.get(code);
            if (!room) {
                sendJson(ws, { type: 'ERROR', message: 'Room not found' });
                return;
            }
            if (room.client) {
                sendJson(ws, { type: 'ERROR', message: 'Room is full' });
                return;
            }
            room.client = ws;
            ws.roomCode = code;
            ws.role = 'client';

            sendJson(ws, { type: 'JOINED_ROOM', roomCode: code });
            sendJson(room.host, { type: 'OPPONENT_JOINED' });
            console.log(`Player joined room: ${code}`);
            return;
        }

        // 3. Relay gameplay messages (PLAYER_INFO, START_MATCH, BOARD_UPDATE, MATCH_WON)
        if (ws.roomCode && rooms.has(ws.roomCode)) {
            const room = rooms.get(ws.roomCode);
            const target = (ws.role === 'host') ? room.client : room.host;
            sendJson(target, msg);
        }
    });

    ws.on('close', () => {
        if (ws.roomCode && rooms.has(ws.roomCode)) {
            const room = rooms.get(ws.roomCode);
            const other = (ws.role === 'host') ? room.client : room.host;
            sendJson(other, { type: 'OPPONENT_LEFT' });
            rooms.delete(ws.roomCode);
            console.log(`Room closed: ${ws.roomCode}`);
        }
    });
});

server.listen(PORT, () => {
    console.log(`Genius Square Server running on port ${PORT} (Supabase DB: ${DB_CONFIGURED ? 'ENABLED' : 'NOT CONFIGURED'})`);
});
