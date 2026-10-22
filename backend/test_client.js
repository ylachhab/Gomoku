// // Usage (server must be running):  node test_client.js
// // Talks to backend/server.js the same way the browser does.
// // Put this file in backend/ (next to server.js) so `require('ws')` is found.
// const WebSocket = require('ws');

// const ws = new WebSocket('ws://localhost:8080');
// const send = (obj) => ws.send(typeof obj === 'string' ? obj : JSON.stringify(obj));

// // [name, action, wait for a reply whose player is X (optional)]
// const steps = [
//     ['new_game',          () => send({ type: 'new_game' })],
//     ['valid move 9 9',    () => send({ type: 'move', x: 9, y: 9 }), 'WHITE'], // human, then AI answers
//     ['invalid JSON',      () => send('this is not json')],
//     ['unknown type',      () => send({ type: 'banana' })],
//     ['move out of board', () => send({ type: 'move', x: 99, y: 99 })],
//     ['move not numbers',  () => send({ type: 'move', x: 'abc', y: null })],
//     ['occupied cell',     () => send({ type: 'move', x: 9, y: 9 })],
// ];

// let i = 0;
// let waitingFor = null;
// let timer = null;

// function next() {
//     clearTimeout(timer);
//     if (i >= steps.length) {
//         console.log('\nDone. If you see this, the server survived every step.');
//         setTimeout(() => process.exit(0), 500);
//         return;
//     }
//     const [name, run, expectPlayer] = steps[i++];
//     waitingFor = expectPlayer || null;
//     console.log(`\n>>> ${name}`);
//     run();
//     // If nothing answers in 3s, move on (some inputs may legitimately get no reply)
//     timer = setTimeout(() => { console.log('(no reply within 3s)'); next(); }, 3000);
// }

// ws.on('open', () => { console.log('Connected'); next(); });

// ws.on('message', (data) => {
//     const text = data.toString();
//     let msg;
//     try {
//         msg = JSON.parse(text);
//     } catch (e) {
//         console.log('<<< [NOT JSON - the browser would choke on this]', text);
//         return;                      // do not advance on noise
//     }
//     console.log('<<<', text);
//     if (waitingFor && msg.player !== waitingFor) return;   // still waiting for the AI's move
//     setTimeout(next, 200);
// });

// ws.on('error', (e) => console.error('WS error:', e.message));
// ws.on('close', () => console.log('Connection closed'));

// Usage (server.js must be running):  node test_client.js
// Put this file in backend/ (next to server.js) so require('ws') is found.
const WebSocket = require('ws');

const ws = new WebSocket('ws://localhost:8080');
const queue = [];
let waiter = null;

ws.on('message', (data) => {
    const text = data.toString();
    let msg;
    try { msg = JSON.parse(text); }
    catch (e) { msg = { type: '__not_json', raw: text }; }   // the browser would choke on this
    if (waiter) { const w = waiter; waiter = null; w(msg); }
    else queue.push(msg);
});

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const send = (obj) => ws.send(typeof obj === 'string' ? obj : JSON.stringify(obj));

function nextMsg(ms = 3000) {
    if (queue.length) return Promise.resolve(queue.shift());
    return new Promise((resolve, reject) => {
        const t = setTimeout(() => { waiter = null; reject(new Error('timeout: no message received')); }, ms);
        waiter = (m) => { clearTimeout(t); resolve(m); };
    });
}

// Passes only if NOTHING arrives during `ms`.
async function expectSilence(ms) {
    let m;
    try { m = await nextMsg(ms); } catch (e) { return; }
    throw new Error('unexpected message: ' + JSON.stringify(m));
}

function check(cond, what, got) {
    if (!cond) throw new Error(`expected ${what}, got ${JSON.stringify(got)}`);
}
const isMove = (m, player, x, y) =>
    m.type === 'move' && m.player === player && m.result === 'OK' &&
    (x === undefined || (m.x === x && m.y === y));

async function newGame(mode, humanColor) {
    send({ type: 'new_game', mode, humanColor });
    const m = await nextMsg();
    check(m.type === 'new_game' && m.ok === true, 'new_game ok', m);
}

const tests = [
    ['pva, human BLACK: human moves, AI (WHITE) answers', async () => {
        await newGame('pva', 'black');
        send({ type: 'move', x: 9, y: 9 });
        const h = await nextMsg();
        check(isMove(h, 'BLACK', 9, 9) && h.winner === null, 'BLACK OK at 9,9', h);
        const a = await nextMsg();
        check(isMove(a, 'WHITE') && typeof a.timeMs === 'number', 'WHITE AI move with timeMs', a);
        await expectSilence(700);
    }],

    ['pva, human WHITE: AI (BLACK) opens at 9,9 by itself', async () => {
        await newGame('pva', 'white');
        const a = await nextMsg();
        check(isMove(a, 'BLACK', 9, 9) && typeof a.timeMs === 'number', 'BLACK AI opening at 9,9', a);
        await expectSilence(700);
    }],

    ['pva, human WHITE: human answers, AI replies', async () => {
        await newGame('pva', 'white');
        await nextMsg();                               // AI opening
        send({ type: 'move', x: 5, y: 5 });
        const h = await nextMsg();
        check(isMove(h, 'WHITE', 5, 5), 'WHITE OK at 5,5', h);
        const a = await nextMsg();
        check(isMove(a, 'BLACK'), 'BLACK AI move', a);
        await expectSilence(700);
    }],

    ['pvp: moves alternate BLACK/WHITE, AI never plays', async () => {
        await newGame('pvp', 'black');
        const moves = [[9, 9, 'BLACK'], [9, 10, 'WHITE'], [10, 9, 'BLACK']];
        for (const [x, y, p] of moves) {
            send({ type: 'move', x, y });
            const m = await nextMsg();
            check(isMove(m, p, x, y), `${p} OK at ${x},${y}`, m);
        }
        await expectSilence(900);
    }],

    ['pva: two moves back to back -> second gets NOT_YOUR_TURN', async () => {
        await newGame('pva', 'black');
        send({ type: 'move', x: 9, y: 9 });
        send({ type: 'move', x: 5, y: 5 });            // sent before the AI answered
        const got = [await nextMsg(), await nextMsg(), await nextMsg()];
        check(got.some((m) => isMove(m, 'BLACK', 9, 9)), 'the first human move OK', got);
        check(got.some((m) => m.type === 'error' && m.code === 'NOT_YOUR_TURN'), 'a NOT_YOUR_TURN error', got);
        check(got.some((m) => isMove(m, 'WHITE')), 'the AI move', got);
        await expectSilence(700);
    }],

    ['five in a row -> winner, then GAME_OVER, then new_game resets', async () => {
        await newGame('pvp', 'black');
        const seq = [[9, 9], [0, 0], [9, 10], [0, 2], [9, 11], [0, 4], [9, 12], [0, 6], [9, 13]];
        let last;
        for (const [x, y] of seq) { send({ type: 'move', x, y }); last = await nextMsg(); }
        check(last.winner === 'BLACK', 'winner BLACK', last);
        send({ type: 'move', x: 5, y: 5 });
        const e = await nextMsg();
        check(e.type === 'error' && e.code === 'GAME_OVER', 'GAME_OVER error', e);
        await newGame('pvp', 'black');
        send({ type: 'move', x: 9, y: 9 });
        const m = await nextMsg();
        check(isMove(m, 'BLACK', 9, 9), 'move works again after new_game', m);
    }],

    ['new_game with a bad mode -> error', async () => {
        send({ type: 'new_game', mode: 'banana', humanColor: 'black' });
        const m = await nextMsg();
        check(m.type === 'error', 'error', m);
        await expectSilence(300);
    }],

    ['new_game with a bad color -> error', async () => {
        send({ type: 'new_game', mode: 'pva', humanColor: 'green' });
        const m = await nextMsg();
        check(m.type === 'error', 'error', m);
        await expectSilence(300);
    }],

    ['garbage input -> errors only, nothing reaches the game', async () => {
        await newGame('pva', 'black');
        const bad = ['this is not json', { type: 'banana' }, { type: 'move', x: 99, y: 99 },
                     { type: 'move', x: 'abc', y: null }, { x: 1, y: 2 }];
        for (const b of bad) {
            send(b);
            const m = await nextMsg();
            check(m.type === 'error', `error for ${JSON.stringify(b)}`, m);
        }
        await expectSilence(500);
    }],
];

(async () => {
    await new Promise((res, rej) => { ws.on('open', res); ws.on('error', rej); });
    let failed = 0;
    for (const [name, fn] of tests) {
        queue.length = 0;
        try {
            await fn();
            console.log('PASS', name);
        } catch (e) {
            failed++;
            console.log('FAIL', name, '\n     ->', e.message);
        }
        await sleep(400);              // let any late AI reply land before the next test
    }
    console.log(failed === 0 ? '\nAll tests passed.' : `\n${failed} test(s) failed.`);
    process.exit(failed ? 1 : 0);
})().catch((e) => { console.error('Could not run tests:', e.message); process.exit(1); });