import { FaCrown } from 'react-icons/fa';

export default function WinPopup({ winnerName, winnerAvatar, winnerColor, mode, onPlayAgain, onClose }) {
    if (!winnerName) return null;

    const isAiWin = winnerName === 'AI';
    const winnerStoneColor = winnerColor === 'black' ? 'Black' : 'White';
    const subtitle = mode === 'aivai'
        ? `${winnerName} win this game.`
        : isAiWin
            ? `You lost the game to ${winnerName}.`
            : `Congratulations! ${winnerName} you win this round.`;

    return (
        <div className="fixed inset-0 z-[60] flex items-center justify-center bg-[#1b1a18]/55 backdrop-blur-sm px-4">
            <div className="relative w-full max-w-md overflow-hidden rounded-[28px] border border-[#d8c9aa] bg-[#f4ead2] p-6 shadow-[0_20px_60px_rgba(0,0,0,0.25)]">
                <img
                    src="/popups_backg/secondPopup_revers.png"
                    alt=""
                    aria-hidden="true"
                    className="pointer-events-none absolute -left-6 -top-6 z-0 w-32 select-none object-contain opacity-80 sm:w-40"
                />
                <img
                    src="/popups_backg/secondPopup_Back.png"
                    alt=""
                    aria-hidden="true"
                    className="pointer-events-none absolute -right-6 -bottom-19 z-0 w-32 select-none object-contain opacity-80 sm:w-40"
                />
                <div className="relative z-10 flex flex-col items-center text-center">
                    <div className="relative mb-4 mt-2">
                        <div
                            className={`flex h-24 w-24 items-center justify-center overflow-hidden rounded-full border-4 ring-4 ring-[#C29B38]/35 shadow-lg ${winnerColor === 'white' ? 'border-[#f6f5f1] bg-white' : 'border-[#2a2a2a] bg-black'
                                }`}
                        >
                            <img
                                src={winnerAvatar}
                                alt={winnerName}
                                className="h-full w-full object-cover"
                            />
                        </div>
                        <div className="absolute -top-6 left-1/2 -translate-x-1/2 text-[#C29B38] drop-shadow-[0_1px_1px_rgba(62,50,36,0.55)]">
                            <FaCrown aria-hidden="true" className="text-2xl" />
                        </div>
                    </div>

                    <p className="text-[11px] font-semibold uppercase tracking-[0.28em] text-[#796d5f]">
                        {isAiWin ? 'Defeat' : 'Winner'}
                    </p>
                    <h2 className="mt-2 text-3xl font-bold text-[#2c2317]">{winnerName}</h2>
                    <p className="mt-2 text-sm text-[#5d5147]">
                        {subtitle}
                    </p>
                </div>

                <div className="mt-6 flex gap-3">
                    <button
                        onClick={onPlayAgain}
                        className="flex-1 rounded-full bg-[#2b352c] px-4 py-3 text-sm font-semibold text-[#f9efe2] transition hover:bg-[#38463a]"
                    >
                        {mode === 'aivai' ? 'Watch Again' : 'Play Again'}
                    </button>
                    <button
                        onClick={onClose}
                        className="flex-1 rounded-full border border-[#d1c0a2] bg-[#f8f1e2] px-4 py-3 text-sm font-semibold text-[#3e3329] transition hover:bg-[#efe4d0]"
                    >
                        Close
                    </button>
                </div>
            </div>
        </div>
    );
}
