import { Link } from 'react-router-dom';

export default function Home() {
  return (
    <div className=" pb-40">

      <div className="flex flex-col items-center z-10 w-full max-w-4xl mx-auto t-20 md:pt-24">
        

       <h1 className="font-finger text-6xl md:text-9xl text-text tracking-wider mb-2 text-center [-webkit-text-stroke:1.5px_var(--color-text)]">
          GOMOKU
        </h1>

       <p className="font-arya font-bold text-text text-lg md:text-3xl  mb-8 tracking-wide text-center">
          Five stones. Endless possibilities.
        </p>

        <div className="grid grid-cols-1 md:grid-cols-2 gap-6 w-full mb-8">
          {/* Card 1: Play vs AI */}
          <div className="bg-[#232C22]/85 text-text-light p-8 md:p-15 rounded-3xl flex flex-col items-center text-center shadow-xl border border-white/10">
            {/* Robot Icon */}
            <img 
              src="icons/robot.png" 
              alt="AI Robot Icon" 
              className="h-20 w-20 mb-6 object-contain" 
            />
            <h2 className="text-xl font-bold mb-2">Play vs AI</h2>
            <p className="text-sm font-inria md:text-lg mb-6">Challenge the computer and improve your skills.</p>
            <Link 
              to="/play" 
              className="px-6 py-2 bg-[#e3d1b3] text-[#232C22]/85 rounded-full hover:bg-white transition-colors"
            >
              Play Now &rarr;
            </Link>
          </div>

          {/* Card 2: Local PvP */}
          <div className="bg-[#82463C]/85 text-text-light p-8 md:p-15 rounded-3xl flex flex-col items-center text-center shadow-xl border border-white/10">
            <img 
              src="icons/local.png" 
              alt="AI Robot Icon" 
              className="h-20 w-20 mb-6 object-contain" 
            />
            <h2 className="text-xl font-bold mb-2">local PvP</h2>
            <p className="text-sm md:text-lg font-inria mb-6 ">Play with a friend on the same device. No internet needed</p>
            <Link 
              to="/play" 
              className="px-6 py-2 bg-[#e3d1b3]  text-[#82463C]/85 rounded-full hover:bg-white transition-colors"
            >
              Play Now &rarr;
            </Link>
          </div>
        </div>
      </div>

      {/* 2. Absolute-Pinned Bottom Wave Section */}
     <div className="absolute font-arya bottom-0 left-0 right-0 w-full leading-none z-20">
  {/* Leaderboard Links Overlay */}
  <div className="absolute bottom-10 md:bottom-14 left-0 right-0 z-30 flex justify-center items-center gap-6 text-text-light text-sm md:text-base font-medium">
    <Link 
      to="/leaderboard" 
      className="flex items-center gap-2 md:text-2xl text-[#E8D6BC] hover:opacity-80 transition-opacity"
    >
      <img 
        src="icons/top.png" 
        alt="top players" 
        className="h-7 w-7 md:h-8 md:w-8 object-contain" 
      /> 
      <span>Top Players</span>
    </Link>
    
    <span className="text-white/40">|</span>
    
    <Link 
      to="/leaderboard" 
      className="flex items-center gap-2 md:text-2xl text-[#E8D6BC] hover:opacity-80 transition-opacity"
    >
      <img 
        src="icons/leadrboard.png" 
        alt="View Leaderboard" 
        className="h-7 w-7 md:h-8 md:w-8 object-contain" 
      /> 
      <span>View Leaderboard</span>
    </Link>
  </div>

  {/* Full-Width Responsive Wave SVG */}
  <img 
    src="/shape.svg" 
    alt="Wave decoration" 
    className="w-full h-auto min-h-[120px] object-cover block translate-y-[1px] select-none pointer-events-none"
  />
</div>

    </div>
  );
}