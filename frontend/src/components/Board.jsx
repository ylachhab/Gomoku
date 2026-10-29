import { useState, useEffect, useRef } from 'react';

const BOARD_SIZE = 19;

export default function Board({ board, lastMove, hintMove, onCellClick, disabled = false }) {
  const [hover, setHover] = useState(null);
  const containerRef = useRef(null);
  const [cellSize, setCellSize] = useState(40);
  const safeCellSize = Number.isFinite(cellSize) && cellSize > 0 ? cellSize : 20;

  // Dynamically calculate cell size based on container width so it's fully responsive
  useEffect(() => {
    function updateSize() {
      if (!containerRef.current) return;

      const clientWidth = Number(containerRef.current.clientWidth || 0);
      if (!Number.isFinite(clientWidth) || clientWidth <= 0) {
        setCellSize(20);
        return;
      }

      const width = clientWidth - 80; // account for padding
      const calculatedSize = Math.floor(width / (BOARD_SIZE - 1));
      const nextSize = Math.max(20, Math.min(45, calculatedSize));
      setCellSize(Number.isFinite(nextSize) ? nextSize : 20);
    }

    updateSize();
    window.addEventListener('resize', updateSize);
    return () => window.removeEventListener('resize', updateSize);
  }, []);

  const boardPixels = safeCellSize * (BOARD_SIZE - 1);

  function getCell(e) {
    const rect = e.currentTarget.getBoundingClientRect();
    const fx = (e.clientX - rect.left) / safeCellSize;
    const fy = (e.clientY - rect.top) / safeCellSize;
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
      const size = safeCellSize * 1.3;
      stones.push(
        <image
          key={`${x}-${y}`}
          href={c === "BLACK" ? "/stones/blackStone.png" : "/stones/whiteStone.png"}
          x={x * safeCellSize - size / 2}
          y={y * safeCellSize - size / 2}
          width={size}
          height={size}
        />
      );
    }
  }

  return (
    <div ref={containerRef} className="bg-[#8a5a3a] p-6 sm:p-10 rounded-xl shadow-2xl w-full flex justify-center overflow-x-auto">
      <div className="relative" style={{ width: boardPixels, height: boardPixels }}>
        {/* Column labels (top) */}
        <div className="absolute -top-5 -left-4 -right-4 flex justify-between text-text-light text-[10px] sm:text-xs">
          {Array.from({ length: BOARD_SIZE }, (_, i) => (
            <span key={i} style={{ width: safeCellSize }} className="flex text-center font-semibold justify-center">{i + 1}</span>
          ))}
        </div>
        {/* Row labels (left) */}
        <div className="absolute -left-5 -top-4 -bottom-3 flex flex-col justify-between text-text-light text-[10px] sm:text-xs">
          {Array.from({ length: BOARD_SIZE }, (_, i) => (
            <span key={i} style={{ height: safeCellSize }} className="flex font-semibold items-center">{i + 1}</span>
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
              <line x1={0} y1={i * safeCellSize} x2={boardPixels} y2={i * safeCellSize} stroke="#000" strokeWidth="0.5" />
              <line x1={i * safeCellSize} y1={0} x2={i * safeCellSize} y2={boardPixels} stroke="#000" strokeWidth="0.5" />
            </g>
          ))}

          {/* Hover highlight */}
          {hover && !disabled && (
            <circle
              cx={hover.x * safeCellSize}
              cy={hover.y * safeCellSize}
              r={safeCellSize * 0.39}
              fill="rgba(80, 80, 80, 0.4)"
              pointerEvents="none"
            />
          )}

          {stones}
          {hintMove && !board[hintMove.x]?.[hintMove.y] && (
            <circle
              cx={hintMove.x * safeCellSize}
              cy={hintMove.y * safeCellSize}
              r={safeCellSize * 0.42}
              fill="rgba(220, 38, 38, 0.18)"
              stroke="#dc2626"
              strokeWidth={3}
              pointerEvents="none"
            />
          )}
          {lastMove && (
            <circle
              cx={lastMove.x * safeCellSize}
              cy={lastMove.y * safeCellSize}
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