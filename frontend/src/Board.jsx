const SIZE = 19;
const CELL = 40;
const MARGIN = 40;
const RADIUS = 16;
const TOTAL = MARGIN * 2 + CELL * (SIZE - 1);

export default function Board({ board, lastMove, onCellClick }) {
  function handleClick(e) {
    const rect = e.currentTarget.getBoundingClientRect();
    const scale = TOTAL / rect.width;
    const px = (e.clientX - rect.left) * scale;
    const py = (e.clientY - rect.top) * scale;

    const fx = (px - MARGIN) / CELL;
    const fy = (py - MARGIN) / CELL;
    const bx = Math.round(fx);
    const by = Math.round(fy);

    if (bx < 0 || bx >= SIZE || by < 0 || by >= SIZE) return;
    if (Math.hypot(fx - bx, fy - by) > 0.35) return;

    onCellClick(bx, by);
  }

  const lines = [];
  for (let i = 0; i < SIZE; i++) {
    const p = MARGIN + i * CELL;
    const end = MARGIN + (SIZE - 1) * CELL;
    lines.push(
      <line key={`h${i}`} x1={MARGIN} y1={p} x2={end} y2={p} stroke="black" />,
      <line key={`v${i}`} x1={p} y1={MARGIN} x2={p} y2={end} stroke="black" />
    );
  }

  const stones = [];
  for (let x = 0; x < SIZE; x++) {
    for (let y = 0; y < SIZE; y++) {
      const c = board[x][y];
      if (!c) continue;
      stones.push(
        <circle
          key={`${x}-${y}`}
          cx={MARGIN + x * CELL}
          cy={MARGIN + y * CELL}
          r={RADIUS}
          fill={c === 'BLACK' ? 'black' : 'white'}
          stroke="#3c3c3c"
        />
      );
    }
  }

  return (
    <svg
      viewBox={`0 0 ${TOTAL} ${TOTAL}`}
      width={TOTAL}
      onClick={handleClick}
      style={{ background: 'var(--color-board)', cursor: 'pointer', maxWidth: '100%' }}
    >
      {lines}
      {stones}
      {lastMove && (
        <circle
          cx={MARGIN + lastMove.x * CELL}
          cy={MARGIN + lastMove.y * CELL}
          r={4}
          fill="red"
        />
      )}
    </svg>
  );
}