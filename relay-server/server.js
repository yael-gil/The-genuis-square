// relay-server/server.js
const { WebSocketServer } = require('ws');

const PORT = process.env.PORT || 8080;
const wss = new WebSocketServer({ port: PORT });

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

console.log(`Genius Square Relay Server running on port ${PORT}`);