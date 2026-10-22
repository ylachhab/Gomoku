// Usage (server must be running):  node test_client.js
// Talks to backend/server.js the same way the browser does.
// Put this file in backend/ (next to server.js) so `require('ws')` is found.
const WebSocket = require('ws');

const ws = new WebSocket('ws://localhost:8080');
const send = (obj) => ws.send(typeof obj === 'string' ? obj : JSON.stringify(obj));

// [name, action, wait for a reply whose player is X (optional)]
const steps = [
    ['new_game',          () => send({ type: 'new_game' })],
    ['valid move 9 9',    () => send({ type: 'move', x: 9, y: 9 }), 'WHITE'], // human, then AI answers
    ['invalid JSON',      () => send('this is not json')],
    ['unknown type',      () => send({ type: 'banana' })],
    ['move out of board', () => send({ type: 'move', x: 99, y: 99 })],
    ['move not numbers',  () => send({ type: 'move', x: 'abc', y: null })],
    ['occupied cell',     () => send({ type: 'move', x: 9, y: 9 })],
];

let i = 0;
let waitingFor = null;
let timer = null;

function next() {
    clearTimeout(timer);
    if (i >= steps.length) {
        console.log('\nDone. If you see this, the server survived every step.');
        setTimeout(() => process.exit(0), 500);
        return;
    }
    const [name, run, expectPlayer] = steps[i++];
    waitingFor = expectPlayer || null;
    console.log(`\n>>> ${name}`);
    run();
    // If nothing answers in 3s, move on (some inputs may legitimately get no reply)
    timer = setTimeout(() => { console.log('(no reply within 3s)'); next(); }, 3000);
}

ws.on('open', () => { console.log('Connected'); next(); });

ws.on('message', (data) => {
    const text = data.toString();
    let msg;
    try {
        msg = JSON.parse(text);
    } catch (e) {
        console.log('<<< [NOT JSON - the browser would choke on this]', text);
        return;                      // do not advance on noise
    }
    console.log('<<<', text);
    if (waitingFor && msg.player !== waitingFor) return;   // still waiting for the AI's move
    setTimeout(next, 200);
});

ws.on('error', (e) => console.error('WS error:', e.message));
ws.on('close', () => console.log('Connection closed'));