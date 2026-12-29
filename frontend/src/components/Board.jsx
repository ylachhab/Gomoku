import { useState } from 'react';

const BOARD_SIZE = 19;
// The grid, labels, and stones share one SVG coordinate system at every width.
const CELL = 32;
const MARGIN = 40;
const GRID = CELL * (BOARD_SIZE - 1);
const SIZE = GRID + 2 * MARGIN;
const STONE = CELL * 1.3;

function getCell(event) {
  const rect = event.currentTarget.getBoundingClientRect();
  const fx = ((event.clientX - rect.left) * SIZE / rect.width - MARGIN) / CELL;
  const fy = ((event.clientY - rect.top) * SIZE / rect.height - MARGIN) / CELL;
  const x = Math.round(fx);
  const y = Math.round(fy);

  if (x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE) return null;
  // Touch uses the nearest intersection. Keep precise targeting for a mouse.
  if (event.nativeEvent.pointerType !== 'touch' && Math.hypot(fx - x, fy - y) > 0.4) return null;
  return { x, y };
}

export default function Board({ board, lastMove, hintMove, onCellClick, disabled = false }) {
  const [hover, setHover] = useState(null);

  function handleClick(event) {
    if (disabled) return;
    const cell = getCell(event);
    if (cell) onCellClick(cell.x, cell.y);
  }

  function handlePointerMove(event) {
    if (disabled || event.pointerType === 'touch') return;
    const cell = getCell(event);
    setHover(cell && !board[cell.x][cell.y] ? cell : null);
  }

  const stones = [];
  for (let x = 0; x < BOARD_SIZE; x++) {
    for (let y = 0; y < BOARD_SIZE; y++) {
      const c = board[x][y];
      if (!c) continue;
      stones.push(
        <image
          key={`${x}-${y}`}
          href={c === 'BLACK' ? '/stones/blackStone.png' : '/stones/whiteStone.png'}
          x={x * CELL - STONE / 2}
          y={y * CELL - STONE / 2}
          width={STONE}
          height={STONE}
        />
      );
    }
  }

  return (
    <svg
      viewBox={`${-MARGIN} ${-MARGIN} ${SIZE} ${SIZE}`}
      className="block aspect-square w-full min-w-0 cursor-pointer touch-manipulation select-none rounded-xl bg-[#8a5a3a] shadow-2xl"
      aria-label="Gomoku board"
      onClick={handleClick}
      onPointerMove={handlePointerMove}
      onPointerLeave={() => setHover(null)}
    >
      <rect width={GRID} height={GRID} fill="var(--color-board)" />
      <g
        textAnchor="middle"
        dominantBaseline="central"
        fill="var(--color-text-light)"
        className="text-[18px] font-semibold sm:text-[13px]"
      >
        {Array.from({ length: BOARD_SIZE }, (_, i) => (
          <g key={i}>
            <text x={i * CELL} y={-26}>{i + 1}</text>
            <text x={-26} y={i * CELL}>{i + 1}</text>
            <path
              d={`M0 ${i * CELL}H${GRID} M${i * CELL} 0V${GRID}`}
              stroke="#000"
              strokeWidth={0.65}
              vectorEffect="non-scaling-stroke"
            />
          </g>
        ))}
      </g>

      {hover && !disabled && !board[hover.x][hover.y] && (
        <circle
          cx={hover.x * CELL}
          cy={hover.y * CELL}
          r={CELL * 0.39}
          fill="rgba(80, 80, 80, 0.4)"
        />
      )}
      {stones}
      {hintMove && !board[hintMove.x]?.[hintMove.y] && (
        <circle
          cx={hintMove.x * CELL}
          cy={hintMove.y * CELL}
          r={CELL * 0.42}
          fill="rgba(220, 38, 38, 0.18)"
          stroke="#dc2626"
          strokeWidth={3}
        />
      )}
      {lastMove && (
        <circle cx={lastMove.x * CELL} cy={lastMove.y * CELL} r={4} fill="red" />
      )}
    </svg>
  );
}
