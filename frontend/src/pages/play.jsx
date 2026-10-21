import { useEffect, useRef, useState } from 'react';
import Board from '../components/Board';

const SIZE = 19;
const emptyBoard = () =>
  Array.from({ length: SIZE }, () => Array(SIZE).fill(null));

export default function Play() {
  const wsRef = useRef(null);
  const [mode, setMode] = useState("ai");
  const [board, setBoard] = useState(emptyBoard);
  const [lastMove, setLastMove] = useState(null);
  const [moves, setMoves] = useState([]);
  const [captures, setCaptures] = useState({ black: 0, white: 0 });
  const [status, setStatus] = useState("Connecting...");
  const [aiTime, setAiTime] = useState(null);
  const [waiting, setWaiting] = useState(true);
  const [gameOver, setGameOver] = useState(false);

  useEffect(() => {
    const ws = new WebSocket('ws://localhost:8080');
    wsRef.current = ws;

    function resetLocal() {
      setBoard(emptyBoard());
      setLastMove(null);
      setMoves([]);
      setCaptures({ black: 0, white: 0 });
      setAiTime(null);
      setGameOver(false);
      setWaiting(false);
      setStatus("Next move: Black");
    }

    function handleMove(msg) {
      if (msg.result === 'OCCUPIED' || msg.result === 'DOUBLE_THREE') {
        setStatus(
          msg.result === 'OCCUPIED'
            ? 'Illegal move: occupied'
            : 'Illegal move: double-three'
        );
        setWaiting(false);
        return;
      }

      setBoard((prev) => {
        const next = prev.map((col) => [...col]);
        next[msg.x][msg.y] = msg.player;
        if (msg.captured) {
          for (const [cx, cy] of msg.captured) next[cx][cy] = null;
        }
        return next;
      });
      setLastMove({ x: msg.x, y: msg.y });
      setMoves((prev) => [
        ...prev,
        {
          num: prev.length + 1,
          player: msg.player === 'BLACK' ? 'black' : 'white',
          coord: `${msg.x + 1}, ${msg.y + 1}`,
        },
      ]);

      if (msg.capturesBlack !== undefined) {
        setCaptures({ black: msg.capturesBlack, white: msg.capturesWhite });
      }
      if (msg.timeMs) setAiTime(msg.timeMs / 1000);

      if (msg.result === 'WIN_ALIGNMENT' || msg.result === 'WIN_CAPTURE') {
        const how = msg.result === 'WIN_ALIGNMENT' ? 'alignment' : 'capture';
        setGameOver(true);
        setStatus(`${msg.winner} wins by ${how}!`);
      } else if (msg.player === 'BLACK') {
        setStatus('AI thinking...');
      } else {
        setWaiting(false);
        setStatus('Next move: Black');
      }
    }

    ws.onopen = () => {
      ws.send(JSON.stringify({ type: 'new_game' }));
    };

    ws.onclose = () => {
      setStatus('Disconnected from server');
      setWaiting(true);
    };

    ws.onmessage = (event) => {
      const msg = JSON.parse(event.data);
      if (msg.type === 'new_game') return resetLocal();
      if (msg.type === 'move') handleMove(msg);
    };

    return () => ws.close();
  }, []);

  function handleCellClick(x, y) {
    const ws = wsRef.current;
    if (gameOver || waiting || !ws || ws.readyState !== WebSocket.OPEN) return;
    setWaiting(true);
    ws.send(JSON.stringify({ type: 'move', x, y }));
  }

  function handleReset() {
    const ws = wsRef.current;
    if (ws && ws.readyState === WebSocket.OPEN)
      ws.send(JSON.stringify({ type: 'new_game' }));
  }

  const thinking = status === 'AI thinking...';

  return (
    <div className="relative min-h-[calc(100vh-73px)] bg-page flex items-center justify-center gap-6 p-6 overflow-x-hidden">
      <div className="absolute inset-0 pointer-events-none select-none overflow-hidden ">
        <img
          src="/backgrounds/1.png"
          alt="Leaderboard Background"
          className="w-full h-full object-cover opacity-50"
        />
      </div>
      <LeftPanel
        mode={mode}
        setMode={setMode}
        captures={captures}
        aiTime={aiTime}
        thinking={thinking}
        onReset={handleReset}
      />
      <Board board={board} lastMove={lastMove} onCellClick={handleCellClick} />
      <RightPanel mode={mode} moves={moves} status={status} />
    </div>
  );
}

function LeftPanel({ mode, setMode, captures, aiTime, thinking, onReset }) {
  return (
    <div className="relative h-[900px] w-72 bg-card rounded-2xl p-5 flex flex-col gap-5 shadow-lg">
      {/* Mode toggle */}
      <div className="flex bg-black/5 rounded-full p-1">
        <button
          onClick={() => setMode("local")}
          className={`flex-1 py-2 rounded-full text-sm font-semibold transition-colors ${mode === "local" ? "bg-primary text-text-light" : "text-text/60"
            }`}
        >
          Local PvP
        </button>
        <button
          onClick={() => setMode("ai")}
          className={`flex-1 py-2 rounded-full text-sm font-semibold transition-colors ${mode === "ai" ? "bg-primary text-text-light" : "text-text/60"
            }`}
        >
          Vs AI
        </button>
      </div>

      {/* Player 1 */}
      <PlayerCard name="Player 1" color="black" label="Black" captures={captures.black} image="/avatars/1.png" stone="/stones/blackStone.png" />

      <div className="flex items-center">
        <div className="flex-grow border-t border-black/15"></div>
        <span className="px-3 text-base font-semibold text-gray-500 uppercase tracking-wider">VS</span>
        <div className="flex-grow border-t border-black/15"></div>
      </div>

      {/* Player 2 */}
      <PlayerCard name={mode === "ai" ? "AI" : "Player 2"} color="white" label="White" captures={captures.white} image="/avatars/2.png" stone="/stones/whiteStone.png" />

      {/* AI timer */}
      {mode === "ai" && <AiTimer aiTime={aiTime} thinking={thinking} />}

      {/* Move suggestion hint */}
      <div className="bg-black/5 rounded-xl p-4">
        <p className="font-semibold text-sm mb-1">💡 Move Suggestion</p>
        <p className="text-xs text-text/70">
          Your move suggestion is highlighted on the board.
        </p>
      </div>

      <button
        onClick={onReset}
        className="mt-auto bg-primary text-text-light py-3 rounded-full font-semibold hover:bg-primary-hover transition-colors"
      >
        ↻ Reset Game
      </button>
    </div>
  );
}

const TIMER_MAX = 1; // seconds that fill the bar completely

function AiTimer({ aiTime, thinking }) {
  const hasTime = aiTime !== null;

  // if (hasTime && aiTime > 1) barColor = "bg-red-400";
  // else if (hasTime && aiTime >= 0.5) barColor = "bg-yellow-400";

  const percent = hasTime ? Math.min((aiTime / TIMER_MAX) * 100, 100) : 0;

  return (
    <div className="bg-[#232C22]/40  text-text-black rounded-xl p-4 shadow-md">
      <p className="text-[12px] uppercase tracking-[0.2em] opacity-70 mb-4">
        AI thinking time
      </p>

      <div className="flex items-baseline justify-center h-12">
        {thinking ? (
          <span className="text-1xl font-bold animate-pulse">Thinking...</span>
        ) : (
          <>
            <span className={`text-2xl font-bold ${hasTime ? "" : "opacity-40"}`}>
              {hasTime ? aiTime.toFixed(2) : "--"}
            </span>
            <span className={`ml-1 text-2xl ${hasTime ? "opacity-80" : "opacity-40"}`}>s</span>
          </>
        )}
      </div>
    </div>
  );
}

function PlayerCard({ name, color, label, captures, image, stone }) {
  return (
    <div className="flex items-center gap-3">
      <div className={`w-[70px] h-[70px] rounded-full border-2 ${color === "black" ? "bg-black" : "bg-white"} border-primary/30`}>
        <img
          src={image}
          alt={`Avatar image`}
          className="w-full h-full rounded-full object-cover"
        />
      </div>
      <div>
        <p className="font-semibold text-sm">{name}</p>
        <p className="text-xs text-text/60 flex items-center gap-1">
          <img
            src={stone}
            alt={`Avatar image`}
            className="w-5 h-5 rounded-full object-cover"
          />
          {label}
        </p>
        <p className="text-xs text-text/60">Captures: {captures}</p>
      </div>
    </div>
  );
}

function RightPanel({ mode, moves, status }) {
  return (
    <div className="relative h-[900px] w-72 bg-card rounded-2xl p-5 flex flex-col gap-5 shadow-lg">
      <div>
        <h3 className="font-semibold mb-3">Game Info</h3>
        <div className="text-sm space-y-2 text-text/80">
          <div className="flex justify-between"><span>Board Size</span><span>19 × 19</span></div>
          <div className="flex justify-between"><span>Rules</span><span>Standard</span></div>
          <div className="flex justify-between"><span>Mode</span><span>{mode === "ai" ? "Vs AI" : "Local PvP"}</span></div>
        </div>
      </div>

      <div className="flex-1 overflow-y-auto">
        <h3 className="font-semibold mb-3">Move History</h3>
        <div className="text-sm space-y-1">
          {moves.map((m) => (
            <div key={m.num} className="flex items-center gap-2 text-text/80">
              <span className="w-4 text-text/40">{m.num}</span>
              <img
                src={m.player === "black" ? "/stones/blackStone.png" : "/stones/whiteStone.png"}
                alt={m.player}
                className="w-5 h-5 object-contain"
              />
              <span>{m.coord}</span>
            </div>
          ))}
        </div>
      </div>

      <div className="bg-black/5 rounded-xl p-3 flex items-center gap-2 text-sm font-medium">
        <span className="inline-block w-3 h-3 rounded-full bg-black" />
        {status}
      </div>
    </div>
  );
}