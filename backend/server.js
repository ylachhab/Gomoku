const { spawn } = require('child_process');
const readline = require('readline');
const WebSocket = require('ws');

// Spawn the C++ engine as a subprocess
const engine = spawn('../engine_server');

const engineOut = readline.createInterface({ input: engine.stdout });

engine.stderr.on('data', (data) => {
    console.error('Engine error:', data.toString());
});

// WebSocket server for the browser to connect to
const wss = new WebSocket.Server({ port: 8080 });
console.log('WebSocket server listening on ws://localhost:8080');

let currentClient = null;

wss.on('connection', (ws) => {
    console.log('Client connected');
    currentClient = ws;

    ws.on('message', (message) => {
        const data = JSON.parse(message.toString());

        if (data.type === 'move') {
            engine.stdin.write(`MOVE ${data.x} ${data.y}\n`);
        } else if (data.type === 'new_game') {
            engine.stdin.write('NEW_GAME\n');
        }
    });

    ws.on('close', () => {
    console.log('Client disconnected');
    if (currentClient === ws) currentClient = null;
});
});

// Relay every line the C++ engine prints back to the connected browser
engineOut.on('line', (line) => {
    console.log('Engine said:', line);
    if (currentClient && currentClient.readyState === WebSocket.OPEN) {
        currentClient.send(line);
    }

    // After a successful human move that didn't end the game,
    // automatically ask the AI to play next.
    try {
        const msg = JSON.parse(line);
        if (msg.type === 'move' && msg.player === 'BLACK' && msg.result === 'OK') {
            engine.stdin.write('AI_MOVE\n');
        }
    } catch (e) {
        // not JSON, ignore
    }
});