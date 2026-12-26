import { useEffect, useRef, useState } from 'react';
import Board from '../components/Board';
import GameSetupModal from '../components/GameSetupModal';
import WinPopup from '../components/WinPopup';
import { Link, useBlocker, useLocation } from 'react-router-dom';
import axios from 'axios';
import { FaLightbulb } from 'react-icons/fa';

const API_URL = import.meta.env.DEV ? (import.meta.env.VITE_API_URL || '') : '';
const SIZE = 19;
const LEGAL_MOVE_RESULTS = new Set(['OK', 'WIN_ALIGNMENT', 'WIN_CAPTURE']);
const emptyBoard = () =>
  Array.from({ length: SIZE }, () => Array(SIZE).fill(null));

export default function Play() {
  const wsRef = useRef(null);
  const placeSoundRef = useRef(null);
  const pendingGameRef = useRef(null);
  const gameConfigRef = useRef({
    mode: 'pvai',
    difficulty: 'Hard',
    humanColor: 'black',
  });
  const location = useLocation();
  const [profile, setProfile] = useState(null);

  const mode = location.state?.mode || 'pvai';
  const pvpState = location.state || {};
  const selectedBackground = Number(location.state?.selectedBackground ?? 0);
  const gameBackground = mode === 'pvai'
    ? (profile?.background || '/backgrounds/1.png')
    : `/backgrounds/${selectedBackground + 1}.png`;
  const savedUsername = typeof window !== 'undefined' ? localStorage.getItem('username') : null;
  const humanColor = (gameConfigRef.current.humanColor || 'black').toLowerCase();
  const playerOneColor = mode === 'pvp' ? 'black' : humanColor;
  const playerTwoColor = mode === 'pvp' ? 'white' : (humanColor === 'black' ? 'white' : 'black');

  const playerOneName = mode === 'pvp'
    ? (pvpState.firstPlayerName || 'Player 1')
    : mode === 'aivai'
      ? 'AI (Black)'
      : (profile?.username || savedUsername || 'Player 1');
  const playerTwoName = mode === 'pvp'
    ? (pvpState.secondPlayerName || 'Player 2')
    : mode === 'aivai'
      ? 'AI (White)'
      : 'AI';
  const playerOneAvatar = mode === 'pvp'
    ? `/avatars/${(Number(pvpState.firstSelectedAvatar ?? 0) + 1)}.png`
    : mode === 'aivai'
      ? '/avatars/aiAvatar.png'
      : (profile?.avatar_url || '/avatars/1.png');
  const playerTwoAvatar = mode === 'pvp'
    ? `/avatars/${(Number(pvpState.secondSelectedAvatar ?? 1) + 1)}.png`
    : '/avatars/aiAvatar.png';
  console.log("Current active mode:", mode);

  const [board, setBoard] = useState(emptyBoard);
  const [lastMove, setLastMove] = useState(null);
  const [hintMove, setHintMove] = useState(null);
  const [hintLoading, setHintLoading] = useState(false);
  const [hintError, setHintError] = useState(null);
  const [boardAlert, setBoardAlert] = useState(null);
  const [moves, setMoves] = useState([]);
  const [captures, setCaptures] = useState({ black: 0, white: 0 });
  const [status, setStatus] = useState("Connecting...");
  const [aiTime, setAiTime] = useState(null);
  const [waiting, setWaiting] = useState(true);
  const [gameOver, setGameOver] = useState(false);
  const [winner, setWinner] = useState(null);
  const [gameStarted, setGameStarted] = useState(false);
  const [socketGeneration, setSocketGeneration] = useState(0);
  const blocker = useBlocker(gameStarted && !gameOver);

  useEffect(() => {
    if (!gameStarted || gameOver) return undefined;

    const confirmBeforeUnload = (event) => {
      event.preventDefault();
      event.returnValue = '';
    };

    window.addEventListener('beforeunload', confirmBeforeUnload);
    return () => window.removeEventListener('beforeunload', confirmBeforeUnload);
  }, [gameStarted, gameOver]);

  useEffect(() => {
    const sound = new Audio('/sounds/stone-place.mp3');
    sound.preload = 'auto';
    placeSoundRef.current = sound;

    return () => {
      sound.pause();
      placeSoundRef.current = null;
    };
  }, []);

  useEffect(() => {
    if (!boardAlert) return undefined;
    const timeoutId = setTimeout(() => setBoardAlert(null), 2800);
    return () => clearTimeout(timeoutId);
  }, [boardAlert]);

  const winnerName = winner
    ? (() => {
      if (mode === 'pvp') {
        return winner === 'BLACK' ? (playerOneName || 'Player 1') : (playerTwoName || 'Player 2');
      }
      if (mode === 'aivai') {
        return winner === 'BLACK' ? 'AI (Black)' : 'AI (White)';
      }

      const humanColor = (gameConfigRef.current.humanColor || 'black').toUpperCase();
      return winner === humanColor
        ? (playerOneName || savedUsername || 'Player 1')
        : 'AI';
    })()
    : null;

  const winnerAvatar = winner
    ? (() => {
      if (mode === 'pvp') {
        return winner === 'BLACK' ? playerOneAvatar : playerTwoAvatar;
      }
      if (mode === 'aivai') return '/avatars/aiAvatar.png';

      const humanColor = (gameConfigRef.current.humanColor || 'black').toUpperCase();
      return winner === humanColor ? playerOneAvatar : playerTwoAvatar;
    })()
    : null;

  const winnerColor = winner
    ? (() => {
      if (mode === 'pvp') {
        return winner === 'BLACK' ? 'black' : 'white';
      }
      if (mode === 'aivai') return winner === 'BLACK' ? 'black' : 'white';

      const humanColor = (gameConfigRef.current.humanColor || 'black').toUpperCase();
      return winner === humanColor ? humanColor.toLowerCase() : (humanColor === 'BLACK' ? 'white' : 'black');
    })()
    : null;

  useEffect(() => {
    gameConfigRef.current = {
      ...gameConfigRef.current,
      mode,
    };
  }, [mode]);

  // Only show the game setup modal for PvAI mode; local PvP starts immediately.
  const [isSetupModalOpen, setIsSetupModalOpen] = useState(mode === 'pvai');

  useEffect(() => {
    setIsSetupModalOpen(mode === 'pvai');
  }, [mode]);

  useEffect(() => {
    const userId = localStorage.getItem('userId');
    if (!userId) return;

    let cancelled = false;
    axios
      .get(`${API_URL}/api/users/${userId}`)
      .then((res) => {
        if (!cancelled) setProfile(res.data);
      })
      .catch((err) => {
        if (err.response?.status === 404) localStorage.removeItem('userId');
        console.error('Error fetching user data:', err);
      });

    return () => {
      cancelled = true;
    };
  }, []);

  const attachAuthToPayload = (payload) => {
    const userId = localStorage.getItem('userId');
    const token = localStorage.getItem('token');

    if (userId && token) {
      return {
        ...payload,
        userId: Number(userId),
        token,
      };
    }

    return payload;
  };

  const startGame = (payload) => {
    const payloadWithAuth = attachAuthToPayload(payload);
    setWinner(null);
    setGameOver(false);
    setHintMove(null);
    setHintLoading(false);
    setHintError(null);
    setBoardAlert(null);
    const ws = wsRef.current;
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify(payloadWithAuth));
    } else {
      pendingGameRef.current = payloadWithAuth;
    }
  };

  useEffect(() => {
    const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
    const ws = new WebSocket(`${protocol}//${window.location.host}/ws`);
    wsRef.current = ws;

    function resetLocal() {
      setGameStarted(true);
      setBoard(emptyBoard());
      setLastMove(null);
      setHintMove(null);
      setHintLoading(false);
      setHintError(null);
      setBoardAlert(null);
      setMoves([]);
      setCaptures({ black: 0, white: 0 });
      setAiTime(null);
      setGameOver(false);
      setWinner(null);
      setWaiting(mode === 'aivai');
      setStatus(mode === 'aivai' ? 'AI Black thinking...' : 'Next move: Black');
    }

    function queueOrSendGame() {
      if (!pendingGameRef.current) return;
      if (ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify(pendingGameRef.current));
        pendingGameRef.current = null;
      }
    }

    function handleMove(msg) {
      if (!LEGAL_MOVE_RESULTS.has(msg.result)) {
        const rejectionMessages = {
          OCCUPIED: 'That intersection is already occupied.',
          DOUBLE_THREE: 'This move creates a double-three.',
          INVALID: 'This move is not allowed by the rules.',
        };
        const reason = rejectionMessages[msg.result] || 'This move violates the rules.';
        setBoardAlert({ title: 'Illegal move', reason });
        setWaiting(false);
        return;
      }

      setHintMove(null);
      setHintLoading(false);
      const placeSound = placeSoundRef.current;
      if (placeSound) {
        placeSound.currentTime = 0;
        placeSound.play().catch(() => {});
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
      if (typeof msg.timeMs === 'number' && Number.isFinite(msg.timeMs)) {
        setAiTime(msg.timeMs / 1000);
      }

      if (msg.result === 'WIN_ALIGNMENT' || msg.result === 'WIN_CAPTURE') {
        const how = msg.result === 'WIN_ALIGNMENT' ? 'alignment' : 'capture';
        const currentWinnerName = (() => {
          if (mode === 'pvp') {
            return msg.winner === 'BLACK' ? (playerOneName || 'Player 1') : (playerTwoName || 'Player 2');
          }

          const humanColor = (gameConfigRef.current.humanColor || 'black').toUpperCase();
          return msg.winner === humanColor
            ? (playerOneName || savedUsername || 'Player 1')
            : 'AI';
        })();

        setWinner(msg.winner);
        setGameOver(true);
        setStatus(`${currentWinnerName} wins by ${how}!`);
        return;
      }

      if (mode === 'pvai') {
        const humanColor = (gameConfigRef.current.humanColor || 'black').toUpperCase();
        const aiColor = humanColor === 'BLACK' ? 'WHITE' : 'BLACK';

        if (msg.player === humanColor) {
          setWaiting(true);
          setStatus('AI thinking...');
          return;
        }

        if (msg.player === aiColor) {
          const nextPlayer = msg.player === 'BLACK' ? 'WHITE' : 'BLACK';
          setWaiting(false);
          setStatus(
            nextPlayer === humanColor
              ? 'Your turn'
              : `Next move: ${nextPlayer === 'BLACK' ? 'Black' : 'White'}`
          );
          return;
        }
      }

      if (mode === 'aivai') {
        const nextPlayer = msg.player === 'BLACK' ? 'White' : 'Black';
        setWaiting(true);
        setStatus(`AI ${nextPlayer} thinking...`);
        return;
      }

      setWaiting(false);
      const nextPlayer = msg.player === 'BLACK' ? 'WHITE' : 'BLACK';
      setStatus(`Next move: ${nextPlayer === 'BLACK' ? 'Black' : 'White'}`);
    }

    ws.onopen = () => {
      console.log("WebSocket connected.");
      queueOrSendGame();

      if (mode === 'pvp' || mode === 'aivai') {
        const payload = {
          type: 'new_game',
          mode,
          humanColor: 'black',
        };
        if (mode === 'aivai') payload.difficulty = 'hard';
        startGame(payload);
      }
    };

    ws.onclose = () => {
      setStatus('Disconnected from server');
      setWaiting(true);
      setHintLoading(false);
    };

    ws.onmessage = (event) => {
      const msg = JSON.parse(event.data);
      if (msg.type === 'new_game') return resetLocal();
      if (msg.type === 'suggest') {
        setHintError(null);
        if (Number.isInteger(msg.x) && Number.isInteger(msg.y) && msg.x >= 0 && msg.x < SIZE && msg.y >= 0 && msg.y < SIZE) {
          setHintMove({ x: msg.x, y: msg.y });
        }
        setHintLoading(false);
        return;
      }
      if (msg.type === 'error') {
        if (msg.code === 'HINT_LIMIT_REACHED') {
          setHintError('You used all 5 hints for this game.');
          setHintMove(null);
          setHintLoading(false);
          setWaiting(false);
          return;
        }
        setStatus(`Error: ${msg.message || 'move rejected'}`);
        setWaiting(false);
        setHintLoading(false);
        return;
      }
      if (msg.type === 'move') handleMove(msg);
    };

    return () => ws.close();
  }, [mode, socketGeneration]);

  function handleCellClick(x, y) {
    const ws = wsRef.current;
    if (mode === 'aivai' || gameOver || waiting || !ws || ws.readyState !== WebSocket.OPEN) return;
    setWaiting(true);
    ws.send(JSON.stringify({ type: 'move', x, y }));
  }

  function handleHintRequest() {
    const ws = wsRef.current;
    if (mode === 'aivai' || gameOver || waiting || !ws || ws.readyState !== WebSocket.OPEN) return;
    setHintMove(null);
    setHintError(null);
    setHintLoading(true);
    ws.send(JSON.stringify({ type: 'hint' }));
  }

  function handleReset() {
    setWinner(null);
    if (mode === 'aivai') {
      pendingGameRef.current = null;
      setWaiting(true);
      setStatus('Restarting AI match...');
      setSocketGeneration((generation) => generation + 1);
      return;
    }

    const payload = {
      type: 'new_game',
      mode: gameConfigRef.current.mode || mode,
      humanColor: (gameConfigRef.current.humanColor || 'black').toLowerCase(),
    };

    if (payload.mode === 'pvai' || payload.mode === 'aivai') {
      payload.difficulty = gameConfigRef.current.difficulty || 'hard';
    }

    startGame(payload);
  }

  const thinking = status === 'AI thinking...';

  return (
    <div className="relative min-h-[calc(100vh-73px)] w-full bg-page flex flex-col xl:flex-row items-center justify-center gap-4 lg:gap-6 p-4 lg:p-6 overflow-x-hidden">
      <div className="absolute inset-0 pointer-events-none select-none overflow-hidden">
        <img
          src={gameBackground}
          alt="Game Background"
          className="w-full h-full object-cover opacity-50"
        />
      </div>

      {/* Game Setup Modal Popup on entry */}
      <GameSetupModal
        isOpen={isSetupModalOpen}
        onClose={() => setIsSetupModalOpen(false)}
        onStartGame={({ difficulty, stoneColor }) => {
          console.log("Game Config Selected from Modal:", { difficulty, stoneColor });
          gameConfigRef.current = {
            mode,
            difficulty,
            humanColor: stoneColor,
          };
          setIsSetupModalOpen(false);
          setWaiting(false);

          const payload = {
            type: 'new_game',
            mode: mode,
            difficulty: difficulty,
            humanColor: stoneColor,
          };

          startGame(payload);
        }}
      />

      <WinPopup
        winnerName={winnerName}
        winnerAvatar={winnerAvatar}
        winnerColor={winnerColor}
        mode={mode}
        onPlayAgain={handleReset}
        onClose={() => setWinner(null)}
      />

      {blocker.state === 'blocked' && (
        <div className="fixed inset-0 z-[80] flex items-center justify-center bg-[#1b1a18]/60 px-4 backdrop-blur-sm">
          <div
            role="alertdialog"
            aria-modal="true"
            aria-labelledby="leave-game-title"
            aria-describedby="leave-game-description"
            className="w-full max-w-sm rounded-2xl border border-[#D5C3A5] bg-[#F4EBD0] p-6 text-center shadow-[0_24px_70px_rgba(0,0,0,0.35)]"
          >
            <h2 id="leave-game-title" className="font-serif text-xl font-bold text-[#3E3224]">
              Leave this game?
            </h2>
            <p id="leave-game-description" className="mt-2 text-sm text-[#6F5E49]">
              Leaving now will end your current match.
            </p>
            <div className="mt-6 flex gap-3">
              <button
                type="button"
                onClick={() => blocker.reset()}
                className="flex-1 rounded-full border border-[#BDA982] bg-[#FBF4E4] px-4 py-2.5 text-sm font-semibold text-[#3E3224] transition hover:bg-[#EFE2C8]"
              >
                Stay in game
              </button>
              <button
                type="button"
                onClick={() => blocker.proceed()}
                className="flex-1 rounded-full bg-[#2B352C] px-4 py-2.5 text-sm font-semibold text-[#FAF0E1] transition hover:bg-[#384439]"
              >
                Leave game
              </button>
            </div>
          </div>
        </div>
      )}

      {/* Responsive layout wrapper */}
      <div className="relative z-10 w-full max-w-[1400px] flex flex-col xl:flex-row items-center justify-center gap-6">
        <LeftPanel
          mode={mode}
          difficulty={(gameConfigRef.current.difficulty || 'hard').toLowerCase()}
          captures={captures}
          aiTime={aiTime}
          thinking={thinking}
          profile={profile}
          playerOneName={playerOneName}
          playerTwoName={playerTwoName}
          playerOneAvatar={playerOneAvatar}
          playerTwoAvatar={playerTwoAvatar}
          playerOneColor={playerOneColor}
          playerTwoColor={playerTwoColor}
          onReset={handleReset}
          onHint={handleHintRequest}
          hintMove={hintMove}
          hintLoading={hintLoading}
          hintError={hintError}
          hintDisabled={waiting || gameOver || Boolean(hintError)}
        />

        <div className="w-full max-w-[700px]">
          {boardAlert && (
            <div
              role="alert"
              className="mb-3 rounded-xl border border-red-300 bg-red-100 px-3 py-2 text-sm text-red-900 shadow-sm"
            >
              <div className="font-semibold">{boardAlert.title}</div>
              <div className="text-xs text-red-800">{boardAlert.reason}</div>
            </div>
          )}
          <div className="flex items-center justify-center overflow-auto">
            <Board board={board} lastMove={lastMove} hintMove={hintMove} onCellClick={handleCellClick} />
          </div>
        </div>

        <RightPanel
          mode={mode}
          difficulty={gameConfigRef.current.difficulty || 'hard'}
          moves={moves}
          status={status}
          humanColor={humanColor}
        />
      </div>
    </div>
  );
}

function LeftPanel({ mode, difficulty, captures, aiTime, thinking, profile, playerOneName, playerTwoName, playerOneAvatar, playerTwoAvatar, playerOneColor, playerTwoColor, onReset, onHint, hintMove, hintLoading, hintError, hintDisabled }) {
  return (
    <div className="relative w-full xl:w-72 h-auto xl:h-[80vh] max-h-[850px] bg-card rounded-2xl p-4 lg:p-5 flex flex-col gap-4 shadow-lg">
      {/* Mode Label Display */}
      <div className="flex bg-black/5 rounded-full p-1 justify-center items-center">
        <span className="py-2 text-sm font-semibold text-primary">
          {mode === 'pvp' ? 'Local PvP' : mode === 'aivai' ? 'AI vs AI' : 'VS AI'}
        </span>
      </div>

      {/* Players container optimized for responsiveness */}
      <div className="flex xl:flex-col gap-4 justify-between">
        <PlayerCard
          name={playerOneName}
          color={playerOneColor}
          label={playerOneColor === 'black' ? 'Black' : 'White'}
          captures={captures[playerOneColor] ?? 0}
          image={playerOneAvatar}
          stone={playerOneColor === 'black' ? '/stones/blackStone.png' : '/stones/whiteStone.png'}
        />
        <div className="hidden xl:flex items-center">
          <div className="flex-grow border-t border-black/15"></div>
          <span className="px-3 text-base font-semibold text-gray-500 uppercase tracking-wider">VS</span>
          <div className="flex-grow border-t border-black/15"></div>
        </div>
        <PlayerCard
          name={playerTwoName}
          color={playerTwoColor}
          label={playerTwoColor === 'black' ? 'Black' : 'White'}
          captures={captures[playerTwoColor] ?? 0}
          image={playerTwoAvatar}
          stone={playerTwoColor === 'black' ? '/stones/blackStone.png' : '/stones/whiteStone.png'}
        />
      </div>

      {/* AI timer (Only show if mode is pvai) */}
      {mode === 'pvai' && <AiTimer aiTime={aiTime} thinking={thinking} difficulty={difficulty} />}

      {/* Move suggestion hint */}
      {mode !== 'aivai' && (
        <div className="relative w-full overflow-hidden rounded-xl border border-[#D5C3A5] bg-[#F4EBD0] p-3 shadow-[inset_0_0_0_2px_rgba(181,140,94,0.12)]">
          <div className="flex items-center gap-2 text-[#3E3224]">
            <FaLightbulb aria-hidden="true" className="shrink-0 text-lg text-[#9A7542]" />
            <h3 className="font-serif text-base font-bold">Move Suggestion</h3>
          </div>
          <p className="ml-7 mt-1 text-xs leading-relaxed text-[#6F5E49]">
            {hintError
              ? 'You can still play, but no more hints remain this game.'
              : hintMove
                ? 'Your move suggestion is highlighted on the board.'
                : 'Click Hint to get a suggestion.'}
          </p>
          <button
            type="button"
            onClick={onHint}
            disabled={hintDisabled || hintLoading || Boolean(hintError)}
            aria-label={hintMove ? 'Get another move suggestion' : 'Get a move suggestion'}
            className="group relative ml-auto mt-1 block aspect-[3.2/1] w-full max-w-[132px] overflow-hidden rounded-xl focus-visible:outline focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-primary disabled:cursor-not-allowed disabled:opacity-60"
          >
            <img
              src="/Hint_Button.png"
              alt=""
              aria-hidden="true"
              className="pointer-events-none absolute inset-0 h-full w-full object-contain transition-[filter] duration-150 group-hover:brightness-105 group-active:brightness-95"
            />
          </button>
          <p className="min-h-5 pt-1 text-center text-xs text-[#6F5E49]" aria-live="polite">
            {hintError
              ? 'You used all your hints.'
              : hintLoading
                ? 'Finding a move...'
                : hintMove
                  ? `Suggested move: ${hintMove.x + 1}, ${hintMove.y + 1}`
                  : ''}
          </p>
        </div>
      )}

      <button
        onClick={onReset}
        className="w-full xl:mt-auto bg-primary text-text-light py-2.5 xl:py-3 rounded-full font-semibold hover:bg-primary-hover transition-colors cursor-pointer"
      >
        ↻ Reset Game
      </button>
    </div>
  );
}

function AiTimer({ aiTime, thinking, difficulty }) {
  const hasTime = aiTime !== null;
  const displayMilliseconds = difficulty === 'easy' || difficulty === 'medium';
  return (
    <div className="bg-[#232C22]/40 text-text-black rounded-xl p-3 shadow-md">
      <p className="text-[11px] uppercase tracking-[0.2em] opacity-70 mb-2">
        AI thinking time
      </p>
      <div className="flex items-baseline justify-center h-8 xl:h-12">
        {thinking ? (
          <span className="text-lg font-bold animate-pulse">Thinking...</span>
        ) : (
          <>
            <span className={`text-xl xl:text-2xl font-bold ${hasTime ? "" : "opacity-40"}`}>
              {hasTime
                ? (displayMilliseconds ? aiTime * 1000 : aiTime).toFixed(2)
                : "--"}
            </span>
            <span className={`ml-1 text-xl xl:text-2xl ${hasTime ? "opacity-80" : "opacity-40"}`}>
              {displayMilliseconds ? 'ms' : 's'}
            </span>
          </>
        )}
      </div>
    </div>
  );
}

function PlayerCard({ name, color, label, captures, image, stone }) {
  return (
    <div className="flex items-center gap-3">
      <div className={`w-[55px] h-[55px] xl:w-[70px] xl:h-[70px] rounded-full border-2 ${color === "black" ? "bg-black" : "bg-white"} border-primary/30 flex-shrink-0`}>
        <img
          src={image}
          alt="Avatar"
          className="w-full h-full rounded-full object-cover"
        />
      </div>
      <div>
        <p className="font-semibold text-sm">{name}</p>
        <p className="text-xs text-text/60 flex items-center gap-1">
          <img
            src={stone}
            alt="Stone"
            className="w-4 h-4 xl:w-5 xl:h-5 rounded-full object-cover"
          />
          {label}
        </p>
        <p className="text-xs text-text/60">Captures: {captures}</p>
      </div>
    </div>
  );
}

function RightPanel({ mode, difficulty, moves, status, humanColor }) {
  const isAlert = status.startsWith('Illegal move:') || status.startsWith('Error:');
  const difficultyLabel = difficulty ? difficulty.charAt(0).toUpperCase() + difficulty.slice(1) : 'Hard';

  const activeStoneColor = (() => {
    if (isAlert) return null;
    const text = status.toLowerCase();

    if (text.includes('white')) return 'white';
    if (text.includes('black')) return 'black';
    if (text.includes('your turn')) return String(humanColor || 'black').toLowerCase();
    if (text.includes('ai thinking')) {
      return String(humanColor || 'black').toLowerCase() === 'black' ? 'white' : 'black';
    }
    return 'black';
  })();

  return (
    <div className="relative w-full xl:w-72 h-[300px] xl:h-[80vh] max-h-[850px] bg-card rounded-2xl p-4 lg:p-5 flex flex-col gap-4 shadow-lg">
      <div>
        <h3 className="font-semibold mb-2">Game Info</h3>
        <div className="text-xs xl:text-sm space-y-1.5 text-text/80">
          <div className="flex justify-between"><span>Board Size</span><span>19 × 19</span></div>
          <div className="flex justify-between items-center"><span>Rules</span><Link to="/rules" className="font-medium text-[#3E3224] underline underline-offset-2 hover:text-[#A85848]">See Rules</Link></div>
          {mode === 'pvai' && (
            <div className="flex justify-between"><span>Difficulty</span><span>{difficultyLabel}</span></div>
          )}
        </div>
      </div>

      <div className="flex-1 overflow-y-auto">
        <h3 className="font-semibold mb-2">Move History</h3>
        <div className="text-xs xl:text-sm space-y-1">
          {moves.map((m) => (
            <div key={m.num} className="flex items-center gap-2 text-text/80">
              <img
                src="/flower.png"
                alt="Move marker"
                className="h-2.5 w-2.5 xl:h-3 xl:w-3 object-contain"
              />
              <img
                src={m.player === "black" ? "/stones/blackStone.png" : "/stones/whiteStone.png"}
                alt={m.player}
                className="w-4 h-4 xl:w-5 xl:h-5 object-contain"
              />
              <span>{m.coord}</span>
            </div>
          ))}
        </div>
      </div>

      <div
        role={isAlert ? 'alert' : 'status'}
        aria-live={isAlert ? 'assertive' : 'polite'}
        className={`${isAlert ? 'bg-red-100 text-red-900 border border-red-300' : 'bg-black/5'} rounded-xl p-2.5 xl:p-3 flex items-center gap-2 text-xs xl:text-sm font-medium max-w-full`}
      >
        {isAlert ? (
          <span className="inline-block h-3 w-3 flex-shrink-0 rounded-full bg-red-600" />
        ) : (
          <img
            src={activeStoneColor === 'white' ? '/stones/whiteStone.png' : '/stones/blackStone.png'}
            alt={activeStoneColor === 'white' ? 'White stone' : 'Black stone'}
            className="h-5 w-5 flex-shrink-0 object-cover"
          />
        )}
        <span className="truncate">{status}</span>
      </div>
    </div>
  );
}