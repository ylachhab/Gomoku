import { useState, useEffect } from 'react';
import axios from 'axios';

export default function Leaderboard() {
  const [timeframe, setTimeframe] = useState('all'); // 'all' | 'month'

  // Mock data for "All Times"
  const allTimeData = [
    { rank: 1, name: 'Player 1', avatar: '/avatars/1.png', score: 22, totalgames: '80%', badge: '/achivements/top1.png' },
    { rank: 2, name: 'Player 2', avatar: '/avatars/2.png', score: 10, totalgames: '70%', badge: '/achivements/top2.png' },
    { rank: 3, name: 'Player 3', avatar: '/avatars/3.png', score: 8, totalgames: '69%', badge: '/achivements/top3.png' },
    { rank: 4, name: 'Player 4', avatar: '/avatars/1.png', score: 7, totalgames: '66%', badge: null },
    { rank: 5, name: 'Player 5', avatar: '/avatars/2.png', score: 4, totalgames: '66%', badge: null },
    { rank: 6, name: 'You', avatar: '/avatars/3.png', score: 2, totalgames: '62%', badge: null, isUser: true },
    { rank: 7, name: 'Player 7', avatar: '/avatars/1.png', score: 1, totalgames: '50%', badge: null },
  ];

  // Mock data for "Last Month"
  const monthData = [
    { rank: 1, name: 'Player 1', avatar: '/avatars/1.png', score: 12, totalgames: '85%', badge: '/achivements/top1.png' },
    { rank: 2, name: 'Player 3', avatar: '/avatars/3.png', score: 6, totalgames: '72%', badge: '/achivements/top2.png' },
    { rank: 3, name: 'You', avatar: '/avatars/3.png', score: 2, totalgames: '62%', badge: '/achivements/top3.png', isUser: true },
    { rank: 4, name: 'Player 2', avatar: '/avatars/2.png', score: 2, totalgames: '50%', badge: null },
  ];

  const currentData = timeframe === 'all' ? allTimeData : monthData;


  const [leaderboardData, setLeaderboardData] = useState([]);

  return (
    /* 1. Centered Page Layout */
    <div className="relative min-h-[calc(100vh-73px)] bg-[#F5E6D0] text-[#2b2b22] flex flex-col justify-center items-center px-4 py-8 overflow-x-hidden">
      
      {/* Background Graphic Artwork */}
      <div className="absolute inset-0 pointer-events-none select-none overflow-hidden z-0">
        <img
          src="/backgrounds/appBackg.png"
          alt="Leaderboard Background"
          className="w-full h-full object-cover opacity-50"
        />
      </div>

      {/* Main Content Container - Expanded Width (max-w-6xl) */}
      <div className="relative z-10 w-full max-w-6xl mx-auto">
        
        {/* Header Title - Larger Typography */}
        <div className="mb-8">
          <h1 className="font-inria text-4xl md:text-5xl font-bold text-[#2b2b22]">
            Leaderboard
          </h1>
          <p className="font-inria text-base md:text-lg text-gray-700 mt-1.5">
            Top players and their scores
          </p>
        </div>

        {/* Leaderboard Card Container - Larger Padding & Shadow */}
        <div className="bg-[#F8E7CF]/90 backdrop-blur-md rounded-3xl p-6 md:p-10 shadow-2xl border border-white/40">
          
          {/* Timeframe Toggle Buttons - Larger Scale */}
          {/* <div className="flex gap-3 mb-8 bg-[#E6D4BD] p-2 rounded-2xl w-fit">
            <button
              onClick={() => setTimeframe('all')}
              className={`px-8 py-3 rounded-xl font-inria font-semibold text-base transition-all cursor-pointer ${
                timeframe === 'all'
                  ? 'bg-[#986255] text-white shadow-md'
                  : 'text-[#2b2b22] hover:bg-black/5'
              }`}
            >
              All Times
            </button>
            <button
              onClick={() => setTimeframe('month')}
              className={`px-8 py-3 rounded-xl font-inria font-semibold text-sm md:text-base transition-all cursor-pointer ${
                timeframe === 'month'
                  ? 'bg-[#986255] text-white shadow-md'
                  : 'text-[#2b2b22] hover:bg-black/5'
              }`}
            >
              Last Month
            </button>
          </div> */}

          {/* Leaderboard Table Header - Larger Text & Margins */}
          <div className="grid grid-cols-12 gap-3 pb-4 mb-3 px-6 text-sm md:text-base font-bold text-gray-700 border-b border-black/10 pr-8">
            <span className="col-span-1 text-center">#</span>
            <span className="col-span-5">Player</span>
            <span className="col-span-2 text-center">Score</span>
            <span className="col-span-2 text-center">Total Games</span>
            <span className="col-span-2 text-center">Rank</span>
          </div>

          {/* 2. Scrollable Table Body (Sized for exactly 6 rows with height h-20 each) */}
          <div className="space-y-3 max-h-[528px] overflow-y-auto pr-3 custom-leaderboard-scrollbar">
            {currentData.map((player) => (
              <div
                key={player.rank}
                className={`grid grid-cols-12 gap-3 items-center px-6 h-20 rounded-3xl transition-all shrink-0 ${
                  player.isUser
                    ? 'bg-[#232C22]/60 text-white font-bold shadow-lg hover:bg-[#232C22]/80'
                    : 'hover:bg-black/5 text-[#2b2b22]'
                }`}
              >
                {/* # Rank Number */}
                <span className="col-span-1 text-center font-bold text-base md:text-lg">
                  {player.rank}
                </span>

                {/* Player Avatar & Name - Larger Avatar (w-13 h-13 / w-14 h-14) */}
                <div className="col-span-5 flex items-center gap-4 overflow-hidden">
                  <img
                    src={player.avatar}
                    alt={player.name}
                    className="w-12 h-12 md:w-14 md:h-14 rounded-full object-cover border-2 border-white/60 shadow-md shrink-0"
                  />
                  <span className="font-inria text-base md:text-lg font-semibold truncate">
                    {player.name}
                  </span>
                </div>

                {/* Games Won */}
                <span className="col-span-2 text-center font-inria text-base md:text-lg">
                  {player.score}
                </span>

                {/* Win Rate */}
                <span className="col-span-2 text-center font-inria text-base md:text-lg">
                  {player.totalgames}
                </span>

                {/* Rank Badge / Number Cell - Larger Badge (w-12 h-12 / w-14 h-14) */}
                <div className="col-span-2 flex justify-center items-center h-full">
                  {player.badge ? (
                    <img
                      src={player.badge}
                      alt={`Rank ${player.rank} Badge`}
                      className="w-14 h-14 md:w-15 md:h-15 object-contain drop-shadow-md shrink-0"
                    />
                  ) : (
                    <span className="text-base font-bold">{player.rank}</span>
                  )}
                </div>
              </div>
            ))}
          </div>

        </div>
      </div>

      {/* Custom Theme Scrollbar CSS */}
      <style>{`
        .custom-leaderboard-scrollbar::-webkit-scrollbar {
          width: 10px;
        }
        .custom-leaderboard-scrollbar::-webkit-scrollbar-track {
          background: rgba(0, 0, 0, 0.05);
          border-radius: 9999px;
        }
        .custom-leaderboard-scrollbar::-webkit-scrollbar-thumb {
          background: #986255;
          border-radius: 9999px;
        }
        .custom-leaderboard-scrollbar::-webkit-scrollbar-thumb:hover {
          background: #7a4c40;
        }
      `}</style>
    </div>
  );
}