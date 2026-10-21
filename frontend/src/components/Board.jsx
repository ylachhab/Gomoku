import { useState } from 'react';

const BOARD_SIZE = 19;

export default function Board({ board, lastMove, onCellClick, disabled = false }) {
  const [hover, setHover] = useState(null);
  const cellSize = 45;
  const boardPixels = cellSize * (BOARD_SIZE - 1);

  // Mouse position -> nearest intersection (or null)
  function getCell(e) {
    const rect = e.currentTarget.getBoundingClientRect();
    const fx = (e.clientX - rect.left) / cellSize;
    const fy = (e.clientY - rect.top) / cellSize;
    const bx = Math.round(fx);
    const by = Math.round(fy);

    if (bx < 0 || bx >= BOARD_SIZE || by < 0 || by >= BOARD_SIZE) return null;
    if (Math.hypot(fx - bx, fy - by) > 0.4) return null;
    return { x: bx, y: by };
  }

  function handleClick(e) {
    const cell = getCell(e);
    if (cell) onCellClick(cell.x, cell.y);
  }

  function handleMouseMove(e) {
    const cell = getCell(e);
    setHover(cell && !board[cell.x][cell.y] ? cell : null);
  }

  const stones = [];
  for (let x = 0; x < BOARD_SIZE; x++) {
    for (let y = 0; y < BOARD_SIZE; y++) {
      const c = board[x][y];
      if (!c) continue;
      const size = cellSize * 1.3;
      stones.push(
        <image
          key={`${x}-${y}`}
          href={c === "BLACK" ? "/stones/blackStone.png" : "/stones/whiteStone.png"}
          x={x * cellSize - size / 2}
          y={y * cellSize - size / 2}
          width={size}
          height={size}
        />
      );
    }
  }

  return (
    <div className="bg-[#8a5a3a] p-12 rounded-xl shadow-2xl">
      <div className="relative" style={{ width: boardPixels, height: boardPixels }}>
        {/* Column labels (top) */}
        <div className="absolute -top-9 -left-1 -right-8 flex justify-between text-text-light text-xs">
          {Array.from({ length: BOARD_SIZE }, (_, i) => (
            <span key={i} style={{ width: cellSize }} className="flex text-base font-semibold text-center">{i + 1}</span>
          ))}
        </div>
        {/* Row labels (left) */}
        <div className="absolute -left-9 -top-6 -bottom-4 flex flex-col justify-between text-text-light text-xs">
          {Array.from({ length: BOARD_SIZE }, (_, i) => (
            <span key={i} style={{ height: cellSize }} className="flex text-base font-semibold items-center">{i + 1}</span>
          ))}
        </div>

        <svg
          width={boardPixels}
          height={boardPixels}
          onClick={handleClick}
          onMouseMove={handleMouseMove}
          onMouseLeave={() => setHover(null)}
          className="absolute top-0 left-0 overflow-visible cursor-pointer"
        >
          <rect width={boardPixels} height={boardPixels} fill="var(--color-board)" />
          {Array.from({ length: BOARD_SIZE }, (_, i) => (
            <g key={i}>
              <line x1={0} y1={i * cellSize} x2={boardPixels} y2={i * cellSize} stroke="#000" strokeWidth="0.5" />
              <line x1={i * cellSize} y1={0} x2={i * cellSize} y2={boardPixels} stroke="#000" strokeWidth="0.5" />
            </g>
          ))}

          {/* Hover highlight (not a real stone) */}
          {hover && !disabled && (
            <circle
              cx={hover.x * cellSize}
              cy={hover.y * cellSize}
              r={cellSize * 0.39}
              fill="rgba(80, 80, 80, 0.4)"
              pointerEvents="none"
            />
          )}

          {stones}
          {lastMove && (
            <circle
              cx={lastMove.x * cellSize}
              cy={lastMove.y * cellSize}
              r={4}
              fill="red"
              pointerEvents="none"
            />
          )}
        </svg>
      </div>
    </div>
  );
}