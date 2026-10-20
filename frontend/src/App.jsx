// import { useEffect, useRef, useState } from 'react';
// import Board from './Board';
// import StatusBar from './StatusBar';

// const SIZE = 19;
// const emptyBoard = () =>
//   Array.from({ length: SIZE }, () => Array(SIZE).fill(null));

// export default function App() {
//   const wsRef = useRef(null);
//   const [board, setBoard] = useState(emptyBoard);
//   const [lastMove, setLastMove] = useState(null);
//   const [status, setStatus] = useState('Connecting...');
//   const [captures, setCaptures] = useState({ black: 0, white: 0 });
//   const [waiting, setWaiting] = useState(true);
//   const [gameOver, setGameOver] = useState(false);

//   useEffect(() => {
//     const ws = new WebSocket('ws://localhost:8080');
//     wsRef.current = ws;

//     ws.onopen = () => {
//       setStatus('Your turn (Black)');
//       setWaiting(false);
//     };

//     ws.onclose = () => {
//       setStatus('Disconnected from server');
//       setWaiting(true);
//     };

//     ws.onmessage = (event) => {
//       const msg = JSON.parse(event.data);

//       if (msg.type === 'new_game') {
//         setBoard(emptyBoard());
//         setLastMove(null);
//         setCaptures({ black: 0, white: 0 });
//         setGameOver(false);
//         setWaiting(false);
//         setStatus('Your turn (Black)');
//         return;
//       }

//       if (msg.type === 'move') handleMove(msg);
//     };

//     return () => ws.close();
//   }, []);

//   function handleMove(msg) {
//     if (msg.result === 'OCCUPIED' || msg.result === 'DOUBLE_THREE') {
//       setStatus(
//         msg.result === 'OCCUPIED'
//           ? 'Illegal move: occupied'
//           : 'Illegal move: double-three'
//       );
//       setWaiting(false);
//       return;
//     }

//     setBoard((prev) => {
//       const next = prev.map((col) => [...col]);
//       next[msg.x][msg.y] = msg.player;
//       if (msg.captured) {
//         for (const [cx, cy] of msg.captured) next[cx][cy] = null;
//       }
//       return next;
//     });
//     setLastMove({ x: msg.x, y: msg.y });

//     if (msg.capturesBlack !== undefined) {
//       setCaptures({ black: msg.capturesBlack, white: msg.capturesWhite });
//     }

//     if (msg.result === 'WIN_ALIGNMENT' || msg.result === 'WIN_CAPTURE') {
//       const how = msg.result === 'WIN_ALIGNMENT' ? 'alignment' : 'capture';
//       setGameOver(true);
//       setStatus(`${msg.winner} wins by ${how}!`);
//     } else if (msg.player === 'BLACK') {
//       setStatus('AI thinking...');
//     } else {
//       setWaiting(false);
//       const t = msg.timeMs ? ` (${(msg.timeMs / 1000).toFixed(1)}s)` : '';
//       setStatus('Your turn (Black)' + t);
//     }
//   }

//   function handleCellClick(x, y) {
//     const ws = wsRef.current;
//     if (gameOver || waiting || !ws || ws.readyState !== WebSocket.OPEN) return;
//     setWaiting(true);
//     ws.send(JSON.stringify({ type: 'move', x, y }));
//   }

//   function handleNewGame() {
//     const ws = wsRef.current;
//     if (ws && ws.readyState === WebSocket.OPEN)
//       ws.send(JSON.stringify({ type: 'new_game' }));
//   }

//   return (
//     <div className="app">
//       <StatusBar
//         status={status}
//         captures={captures}
//         onNewGame={handleNewGame}
//       />
//       <Board board={board} lastMove={lastMove} onCellClick={handleCellClick} />
//     </div>
//   );
// }

import '@fontsource/finger-paint';
import { Routes, Route } from 'react-router-dom';
import Navbar from './components/Navbar';
import Home from './pages/Home';
import Leaderboard from './pages/leaderboard'

function App() {
  return (
    <div 
      style={{ backgroundImage: 'url(/backgrounds/appBackg.png)' }}
      className="min-h-screen bg-cover bg-center bg-no-repeat"
    >
      <Navbar />
      <Routes>
        <Route path="/" element={<Home />} />
        <Route path="/leaderboard" element={<Leaderboard />} />
      </Routes>
    </div>
  );
}

export default App;