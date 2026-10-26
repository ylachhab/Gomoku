import { useEffect, useState } from 'react';
import { FaTimes, FaCrown } from 'react-icons/fa';

export default function TopPlayersModal({ isOpen, onClose }) {
  const [topPlayers, setTopPlayers] = useState([
    { rank: 2, username: 'SakuraFox', score: 2720, avatar: '/avatars/1.png' },
    { rank: 1, username: 'ZenMaster', score: 2850, avatar: '/avatars/2.png' },
    { rank: 3, username: 'StonePath', score: 2615, avatar: '/avatars/3.png' },
  ]);

  // Close on Escape key press
  useEffect(() => {
    const handleKeyDown = (e) => {
      if (e.key === 'Escape') onClose();
    };
    if (isOpen) {
      document.addEventListener('keydown', handleKeyDown);
    }
    return () => document.removeEventListener('keydown', handleKeyDown);
  }, [isOpen, onClose]);

  if (!isOpen) return null;

  // Podium order: Rank 2 (Left), Rank 1 (Center), Rank 3 (Right)
  const podiumOrder = [
    topPlayers.find((p) => p.rank === 2),
    topPlayers.find((p) => p.rank === 1),
    topPlayers.find((p) => p.rank === 3),
  ];

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center p-4 bg-black/60 backdrop-blur-sm animate-fadeIn">
      {/* Modal Box */}
      <div className="relative w-full max-w-xl bg-[#F4EBD0] border border-[#D5C3A5] rounded-3xl shadow-2xl p-6 md:p-8 flex flex-col items-center overflow-hidden">
        
        {/* Left Cherry Blossom Branch Decoration */}
        <img
          src="/popups_backg/secondPopup_revers.png"
          alt="Cherry Blossom Left"
          className="absolute -left-6 -top-6 w-32 h-auto sm:w-40 opacity-80 pointer-events-none select-none object-contain"
        />

        {/* Right Cherry Blossom Branch Decoration (Reversed) */}
        <img
          src="/popups_backg/secondPopup_Back.png"
          alt="Cherry Blossom Right"
          className="absolute -right-6 -bottom-19 w-32 h-auto sm:w-40 opacity-80 pointer-events-none select-none object-contain"
        />

        {/* Close Button */}
        <button
          onClick={onClose}
          className="absolute top-5 right-5 z-30 text-[#736B5E] hover:text-[#2b2b22] bg-[#E3D0B9]/40 hover:bg-[#E3D0B9] p-2 rounded-full transition-colors cursor-pointer"
        >
          <FaTimes className="text-sm" />
        </button>

        {/* Header Title */}
        <div className="flex flex-col items-center mb-8 z-10">
          <div className="flex items-center justify-center gap-2 mb-2 opacity-40">
            <div className="h-[1px] w-12 bg-[#8C6D53]" />
            <FaCrown className="text-[#8C6D53] text-base mb-1" />
            <div className="h-[1px] w-12 bg-[#8C6D53]" />
          </div>
          <h2 className="font-serif text-1xl md:text-3xl font-bold text-[#3E3224] tracking-wide">
            Top 3 Players
          </h2>
        </div>

        {/* Podium Section (All on the same line) */}
        <div className="flex items-center justify-center gap-4 sm:gap-6 w-full mb-8 z-10">
          {podiumOrder.map((player) => {
            if (!player) return null;
            const isFirst = player.rank === 1;

            return (
              <div
                key={player.rank}
                className="flex flex-col items-center relative"
              >
                {/* Rank Badge Number */}
                <div
                  className={`absolute -top-2.5 z-20 w-6 h-6 rounded-full flex items-center justify-center text-xs font-bold shadow-md ${
                    isFirst
                      ? 'bg-[#C29B38] text-white ring-2 ring-[#F7E8B8]'
                      : player.rank === 2
                      ? 'bg-[#82827A] text-white ring-2 ring-[#D9D9D2]'
                      : 'bg-[#A86E53] text-white ring-2 ring-[#E8D0C2]'
                  }`}
                >
                  {player.rank}
                </div>

                {/* Avatar Circle with Decorative Ring */}
                <div
                  className={`relative rounded-full p-1 shadow-md ${
                    isFirst
                      ? 'w-24 h-24 sm:w-28 sm:h-28 bg-gradient-to-b from-[#E6CA7E] via-[#C29B38] to-[#8C6D28] ring-4 ring-[#E6CD85]/40'
                      : player.rank === 2
                        ? 'w-20 h-20 sm:w-24 sm:h-24 bg-[#82827A] ring-2 ring-[#E3D0B9]'
                      : 'w-20 h-20 sm:w-24 sm:h-24 bg-[#A86E53] ring-2 ring-[#E3D0B9]'
                  }`}
                >
                  <img
                    src={player.avatar}
                    alt={player.username}
                    className="w-full h-full rounded-full object-cover"
                  />
                </div>

                {/* Player Card Banner */}
                <div
                  className={`-mt-3 w-28 sm:w-36 rounded-2xl p-2.5 text-center shadow-sm border ${
                    isFirst
                      ? 'bg-[#F4EBD0] border-[#E6CD85]'
                      : player.rank === 2
                      ? 'bg-[#F4EBD0] border-[#D9D9D2]'
                      :
                        'bg-[#F4EBD0] border-[#DFCCA6]'
                  }`}
                >
                  <p className="font-serif font-bold text-sm sm:text-base text-[#3E3224] truncate">
                    {player.username}
                  </p>
                  <p className="text-xs text-[#7A6B58] flex items-center justify-center gap-1 mt-0.5 font-inria">
                    <span>🌸</span>
                    <span>{player.score}</span>
                  </p>
                </div>
              </div>
            );
          })}
        </div>

      </div>
    </div>
  );
}