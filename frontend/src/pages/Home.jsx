
import { useState } from 'react';
import { Link } from 'react-router-dom';
import PlayVsAiFlow from '../components/PlayVsAiFlow';
import PvPFlow from '../components/PvPFlow';

export default function Home() {
  // const [showModal, setShowModal] = useState(false); 
  const [isAiModalOpen, setIsAiModalOpen] = useState(false);
  const [isLocalModalOpen, setIsLocalModalOpen] = useState(false);


  return (
    <div
      style={{ backgroundImage: 'url(/backgrounds/appBackg.png)' }}
      className="min-h-[calc(100vh-73px)] bg-cover bg-center bg-no-repeat flex flex-col justify-center items-center overflow-hidden pb-32"
    >
      <div className=" min-h-[calc(100vh-73px)] flex flex-col justify-center items-center overflow-hidden pb-32">

        {/* 1. Main Content Container */}
        <div className="flex flex-col items-center z-10 w-full max-w-4xl mx-auto px-6">

          {/* Title */}
          <h1 className="font-finger text-6xl md:text-9xl text-text tracking-wider mb-2 text-center [-webkit-text-stroke:1.5px_var(--color-text)]">
            GOMOKU
          </h1>

          {/* Subtitle */}
          <p className="font-arya font-bold text-text text-lg md:text-3xl mb-8 tracking-wide text-center">
            Five stones. Endless possibilities.
          </p>

          {/* Game Mode Cards */}
          <div className="grid grid-cols-1 md:grid-cols-2 gap-6 w-full mb-8">

            {/* Card 1: Play vs AI */}
            <div className="bg-[#232C22]/85 text-text-light p-8 md:p-12 rounded-3xl flex flex-col items-center text-center shadow-xl border border-white/10">
              <img
                src="icons/robot.png"
                alt="AI Robot Icon"
                className="h-20 w-20 mb-6 object-contain"
              />
              <h2 className="text-xl font-bold mb-2">Play vs AI</h2>
              <p className="text-base md:text-lg font-inria mb-6">Challenge the computer and improve your skills.</p>

              {/* Triggers AI Modal */}
              <button
                onClick={() => setIsAiModalOpen(true)}
                className="px-6 py-2 bg-[#e3d1b3] text-[#232C22]/85  rounded-full hover:bg-[#E8D6BC] transition-colors cursor-pointer"
              >
                Play Now &rarr;
              </button>
            </div>

            {/* Card 2: Local PvP */}
            <div className="bg-[#82463C]/85 text-text-light p-8 md:p-12 rounded-3xl flex flex-col items-center text-center shadow-xl border border-white/10">
              <img
                src="icons/local.png"
                alt="Local PvP Icon"
                className="h-20 w-20 mb-6 object-contain"
              />
              <h2 className="text-xl font-bold mb-2">local PvP</h2>
              <p className="text-base md:text-lg font-inria mb-6">Play with a friend on the same device. No internet needed</p>
              <button
                onClick={() => setIsLocalModalOpen(true)}
                className="px-6 py-2 bg-[#e3d1b3] text-[#82463C]/85  rounded-full hover:bg-[#E8D6BC] transition-colors cursor-pointer"
              >
                Play Now &rarr;
              </button>
            </div>

          </div>
        </div>

        {/* Render the Separate AI Modal Component */}
        <PlayVsAiFlow isOpen={isAiModalOpen} onClose={() => setIsAiModalOpen(false)} />
        <PvPFlow isOpen={isLocalModalOpen} onClose={() => setIsLocalModalOpen(false)} />


        {/* 2. Bottom Wave Section & Leaderboard Links */}
        <div className="absolute font-arya bottom-0 left-0 right-0 w-full leading-none z-20">
          <div className="absolute bottom-10 md:bottom-14 left-0 right-0 z-30 flex justify-center items-center gap-6 text-text-light text-sm md:text-base font-medium -translate-x-6 md:-translate-x-12">
            <Link to="/leaderboard" className="flex items-center gap-2 md:text-2xl text-[#E8D6BC] hover:opacity-80 transition-opacity">
              <img
                src="icons/top.png"
                alt="top players"
                className="h-7 w-7 md:h-8 md:w-8 object-contain"
              />
              <span>Top Players</span>
            </Link>
            <span className="text-white/40">|</span>
            <Link to="/leaderboard" className="flex items-center gap-2 md:text-2xl text-[#E8D6BC] hover:opacity-80 transition-opacity">
              <img
                src="icons/leadrboard.png"
                alt="View Leaderboard"
                className="h-7 w-7 md:h-8 md:w-8 object-contain"
              />
              <span>View Leaderboard</span>
            </Link>
          </div>

          <img
            src="/shape.svg"
            alt="Wave decoration"
            className="w-full h-auto min-h-[120px] object-cover block translate-y-[1px] select-none pointer-events-none"
          />
        </div>

      </div>
    </div>
  );
}