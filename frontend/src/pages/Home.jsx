import { useState } from 'react';
// import PlayVsAiFlow from '../components/PlayVsAiFlow';
import PvPFlow from '../components/PvPFlow';
import TopPlayersModal from '../components/TopPlayersModal';
import { Link, useNavigate } from 'react-router-dom';
// import AiVsAiFlow from '../components/AiVsAiFlow'; // Uncomment when ready

export default function Home() {
  const navigate = useNavigate();
  const [isAiModalOpen, setIsAiModalOpen] = useState(false);
  const [isLocalModalOpen, setIsLocalModalOpen] = useState(false);
  const [isAiVsAiModalOpen, setIsAiVsAiModalOpen] = useState(false);
  const [isTopPlayersOpen, setIsTopPlayersOpen] = useState(false);

  return (
    <div
      // style={{ backgroundImage: 'url(/backgrounds/appBackg.png)' }}
      className="min-h-[calc(100vh-73px)] w-full bg-cover bg-center bg-no-repeat flex flex-col justify-between items-center overflow-hidden relative"
    >
      {/* 1. Main Content Container */}
      <div className="w-full max-w-6xl mx-auto flex flex-col justify-center items-center px-4 py-8 z-10 flex-grow pb-32">

        {/* Title */}
        <h1 className="hidden min-[356px]:block font-finger text-[4.5rem] sm:text-7xl md:text-8xl lg:text-[8rem] xl:text-[9rem] 2xl:text-[10rem] text-text tracking-wider mb-1 text-center [-webkit-text-stroke:1.2px_var(--color-text)]">
          GOMOKU
        </h1>

        {/* Subtitle */}
        <p className="hidden min-[356px]:block font-arya font-bold text-text text-lg md:text-2xl mb-12 md:mb-10 tracking-wide text-center px-2">
          Five stones. Endless possibilities.
        </p>

        {/* Game Mode Cards Grid */}
        <div className="grid grid-cols-1 md:grid-cols-3 gap-6 w-full max-w-6xl mb-6">

          {/* Card 1: Play vs AI */}
          <div className="bg-[#232C22]/85 text-text-light p-6 md:p-8 rounded-3xl flex flex-col items-center text-center shadow-xl border border-white/10">
            <img
              src="icons/robot.png"
              alt="AI Robot Icon"
              className="h-16 w-16 mb-4 object-contain"
            />
            <h2 className="text-lg md:text-xl font-bold mb-1.5">Play vs AI</h2>
            <p className="text-sm md:text-base font-inria mb-6 flex-grow">
              Challenge the computer and improve your skills.
            </p>

            <button
              // onClick={() => setIsAiModalOpen(true)}
              
              onClick={() =>{
                console.log("➡️ NAVIGATING TO PLAY WITH STATE:", { mode: 'pvai' });
                navigate('/play', { state: { mode: 'pvai' } })}}
              className="px-6 py-2.5 bg-[#e3d1b3] text-[#232C22]/85 font-semibold text-xs md:text-sm rounded-full hover:bg-[#E8D6BC] transition-colors cursor-pointer"
            >
              Play Now &rarr;
            </button>
          </div>

          {/* Card 2: Local PvP */}
          <div className="bg-[#82463C]/85 text-text-light p-6 md:p-8 rounded-3xl flex flex-col items-center text-center shadow-xl border border-white/10">
            <img
              src="icons/local.png"
              alt="Local PvP Icon"
              className="h-16 w-16 mb-4 object-contain"
            />
            <h2 className="text-lg md:text-xl font-bold mb-1.5">local PvP</h2>
            <p className="text-sm md:text-base font-inria mb-6 flex-grow">
              Play with a friend on the same device. No internet needed
            </p>

            <button
              onClick={() => setIsLocalModalOpen(true)}
              className="px-6 py-2.5 bg-[#e3d1b3] text-[#82463C]/85 font-semibold text-xs md:text-sm rounded-full hover:bg-[#E8D6BC] transition-colors cursor-pointer"
            >
              Play Now &rarr;
            </button>
          </div>

          {/* Card 3: AI vs AI */}
          <div className="bg-[#A76D5E]/85 text-text-light p-6 md:p-8 rounded-3xl flex flex-col items-center text-center shadow-xl border border-white/10">
            <img
              src="icons/robot.png"
              alt="AI vs AI Icon"
              className="h-16 w-16 mb-4 object-contain"
            />
            <h2 className="text-lg md:text-xl font-bold mb-1.5">AI vs AI</h2>
            <p className="text-sm md:text-base font-inria mb-6 flex-grow">
              Watch two automated engines battle each other out.
            </p>

            <button
              onClick={() => navigate('/play', { state: { mode: 'aivai' } })}
              className="px-6 py-2.5 bg-[#e3d1b3] text-[#A76D5E]/85 font-semibold text-xs md:text-sm rounded-full hover:bg-[#E8D6BC] transition-colors cursor-pointer"
            >
              Watch Now &rarr;
            </button>
          </div>

        </div>
      </div>

      {/* 2. Render Modals */}
      {/* <PlayVsAiFlow isOpen={isAiModalOpen} onClose={() => setIsAiModalOpen(false)} /> */}
      <PvPFlow isOpen={isLocalModalOpen} onClose={() => setIsLocalModalOpen(false)} />
      {/* <AiVsAiFlow isOpen={isAiVsAiModalOpen} onClose={() => setIsAiVsAiModalOpen(false)} /> */}
      
      {/* Top Players Modal rendered at top level */}
      <TopPlayersModal 
        isOpen={isTopPlayersOpen} 
        onClose={() => setIsTopPlayersOpen(false)} 
      />

      {/* 3. Bottom Wave Section & Leaderboard Links */}
      <div className="fixed font-arya bottom-0 left-0 right-0 w-full leading-none z-20 pointer-events-none">
        <div className="absolute bottom-8 md:bottom-12 left-0 right-0 z-30 flex justify-center items-center gap-5 text-text-light text-sm md:text-base font-medium px-4 pointer-events-auto">
          <button
            onClick={() => setIsTopPlayersOpen(true)}
            className="flex items-center gap-2 text-[#E8D6BC] hover:opacity-80 transition-opacity cursor-pointer bg-transparent border-none"
          >
            <img
              src="icons/top.png"
              alt="top players"
              className="h-6 w-6 md:h-7 md:w-7 object-contain"
            />
            <span>Top Players</span>
          </button>

          <span className="text-white/40">|</span>

          <Link to="/leaderboard" className="flex items-center gap-2 text-[#E8D6BC] hover:opacity-80 transition-opacity">
            <img
              src="icons/leadrboard.png"
              alt="View Leaderboard"
              className="h-6 w-6 md:h-7 md:w-7 object-contain"
            />
            <span>View Leaderboard</span>
          </Link>
        </div>

        <img
          src="/shape.svg"
          alt="Wave decoration"
          className="w-full h-auto min-h-[90px] md:min-h-[110px] object-cover block select-none pointer-events-none"
        />
      </div>

    </div>
  );
}