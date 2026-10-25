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
    ['pvai, human BLACK: human moves, AI (WHITE) answers', async () => {
        await newGame('pvai', 'black');
        send({ type: 'move', x: 9, y: 9 });
        const h = await nextMsg();
        check(isMove(h, 'BLACK', 9, 9) && h.winner === null, 'BLACK OK at 9,9', h);
        const a = await nextMsg();
        check(isMove(a, 'WHITE') && typeof a.timeMs === 'number', 'WHITE AI move with timeMs', a);
        await expectSilence(700);
    }],

    ['pvai, human WHITE: AI (BLACK) opens at 9,9 by itself', async () => {
        await newGame('pvai', 'white');
        const a = await nextMsg();
        check(isMove(a, 'BLACK', 9, 9) && typeof a.timeMs === 'number', 'BLACK AI opening at 9,9', a);
        await expectSilence(700);
    }],

    ['pvai, human WHITE: human answers, AI replies', async () => {
        await newGame('pvai', 'white');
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

    ['pvai: two moves back to back -> second is refused (BUSY), never played', async () => {
        await newGame('pvai', 'black');
        send({ type: 'move', x: 9, y: 9 });
        send({ type: 'move', x: 5, y: 5 });            // sent before the AI answered
        const got = [await nextMsg(), await nextMsg(), await nextMsg()];
        check(got.some((m) => isMove(m, 'BLACK', 9, 9)), 'the first human move OK', got);
        check(got.some((m) => m.type === 'error' && m.code === 'BUSY'), 'a BUSY error for the second move', got);
        check(got.some((m) => isMove(m, 'WHITE')), 'the AI move', got);
        check(!got.some((m) => m.type === 'move' && m.x === 5 && m.y === 5), 'move 5,5 never played', got);
        await expectSilence(700);
    }],

    ['new_game while the AI is thinking -> BUSY, current game goes on', async () => {
        await newGame('pvai', 'black');
        send({ type: 'move', x: 9, y: 9 });
        send({ type: 'new_game', mode: 'pvai', humanColor: 'white' });   // AI is thinking
        const got = [await nextMsg(), await nextMsg(), await nextMsg()];
        check(got.some((m) => m.type === 'error' && m.code === 'BUSY'), 'a BUSY error', got);
        check(!got.some((m) => m.type === 'new_game'), 'no new_game was executed', got);
        check(got.some((m) => isMove(m, 'WHITE')), 'the AI still answered the old game', got);
        await expectSilence(500);
        send({ type: 'move', x: 5, y: 5 });            // game is still pvai, human BLACK
        const h = await nextMsg();
        check(isMove(h, 'BLACK', 5, 5), 'old game continues (human is still BLACK)', h);
        await nextMsg();                               // AI answer
    }],

    ['busy is released after a rejected move (OCCUPIED)', async () => {
        await newGame('pvai', 'black');
        send({ type: 'move', x: 9, y: 9 });
        await nextMsg(); await nextMsg();              // human + AI
        send({ type: 'move', x: 9, y: 9 });            // occupied
        const o = await nextMsg();
        check(o.type === 'move' && o.result === 'OCCUPIED', 'OCCUPIED', o);
        await expectSilence(500);                      // AI must not move
        send({ type: 'move', x: 0, y: 0 });            // must NOT be refused as BUSY
        const h = await nextMsg();
        check(isMove(h, 'BLACK', 0, 0), 'next move accepted (not stuck busy)', h);
        await nextMsg();                               // AI answer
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
        send({ type: 'new_game', mode: 'pvai', humanColor: 'green' });
        const m = await nextMsg();
        check(m.type === 'error', 'error', m);
        await expectSilence(300);
    }],

    ['suggest in pvp: legal move for the player to move, board unchanged', async () => {
        await newGame('pvp', 'black');
        send({ type: 'hint' });
        const s1 = await nextMsg();
        check(s1.type === 'suggest' && s1.player === 'BLACK' &&
              Number.isInteger(s1.x) && Number.isInteger(s1.y) && typeof s1.timeMs === 'number',
              'suggest for BLACK with x,y,timeMs', s1);
        await expectSilence(300);                       // nothing was played
        send({ type: 'move', x: s1.x, y: s1.y });       // the suggestion is playable
        const m = await nextMsg();
        check(isMove(m, 'BLACK', s1.x, s1.y), 'BLACK plays the suggested cell', m);
        send({ type: 'hint' });
        const s2 = await nextMsg();
        check(s2.type === 'suggest' && s2.player === 'WHITE', 'suggest now for WHITE', s2);
    }],

    ['hint in pvai is rejected without changing the turn', async () => {
        await newGame('pvai', 'black');
        send({ type: 'move', x: 9, y: 9 });
        await nextMsg();                                // human move
        await nextMsg();                                // AI answer
        send({ type: 'hint' });
        const s = await nextMsg();
        check(s.type === 'error' && s.code === 'INVALID', 'PvAI hint rejected', s);
        await expectSilence(300);
        send({ type: 'move', x: 18, y: 18 });
        check(isMove(await nextMsg(), 'BLACK', 18, 18), 'BLACK can still move', null);
        check(isMove(await nextMsg(), 'WHITE'), 'AI answers as WHITE', null);
    }],

    ['hint when human is WHITE is rejected, AI keeps playing BLACK', async () => {
        await newGame('pvai', 'white');
        await nextMsg();                                // AI opening
        send({ type: 'hint' });
        const s = await nextMsg();
        check(s.type === 'error' && s.code === 'INVALID', 'PvAI hint rejected', s);
        await expectSilence(300);
        send({ type: 'move', x: 18, y: 18 });
        const h = await nextMsg();
        check(isMove(h, 'WHITE', 18, 18), 'WHITE can still move', h);
        const a = await nextMsg();
        check(isMove(a, 'BLACK'), 'AI still answers as BLACK', a);
    }],

    ['suggest after the game is over -> GAME_OVER', async () => {
        await newGame('pvp', 'black');
        const seq = [[9, 9], [0, 0], [9, 10], [0, 2], [9, 11], [0, 4], [9, 12], [0, 6], [9, 13]];
        for (const [x, y] of seq) { send({ type: 'move', x, y }); await nextMsg(); }
        send({ type: 'hint' });
        const e = await nextMsg();
        check(e.type === 'error' && e.code === 'GAME_OVER', 'GAME_OVER error', e);
    }],

    ['garbage input -> errors only, nothing reaches the game', async () => {
        await newGame('pvai', 'black');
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
