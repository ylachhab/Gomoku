import { useEffect, useState } from 'react';
import { FaTimes } from 'react-icons/fa';

export default function GameSetupModal({ isOpen, onClose, onStartGame }) {
  const [difficulty, setDifficulty] = useState('hard'); // 'easy' | 'medium' | 'hard'
  const [stoneColor, setStoneColor] = useState('black'); // 'black' | 'white'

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

  const handleStartGame = () => {
    console.log(`Starting game with Difficulty: ${difficulty}, Stone: ${stoneColor}`);
    // Add your game initiation logic or route navigation here

    if (typeof onStartGame === 'function') {
      onStartGame({ difficulty, stoneColor });
    }
    onClose();
  };

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center p-4 bg-[#1a1712]/60 backdrop-blur-sm animate-fadeIn">
      {/* Modal Container */}
      <div className="relative w-full max-w-4xl overflow-hidden rounded-[32px] border border-[#D5C3A5] bg-[#F4EBD0] shadow-[0_30px_80px_rgba(40,25,10,0.35)] flex flex-col md:flex-row">
        <div className="absolute inset-0 bg-[radial-gradient(circle_at_top_left,_rgba(255,255,255,0.35),_transparent_34%)] pointer-events-none" />

        {/* Close Button */}
        {/* <button
          onClick={onClose}
          className="absolute top-5 right-5 z-30 rounded-full bg-[#E3D0B9]/60 p-2 text-[#736B5E] transition hover:bg-[#E3D0B9] hover:text-[#2b2b22] cursor-pointer"
        >
          <FaTimes className="text-sm" />
        </button> */}

        {/* Left Side: Options & Controls */}
        <div className="relative z-10 w-full md:w-3/5 p-6 sm:p-8 flex flex-col justify-between">
          <div>
            {/* Header Title */}
            <div className="mb-1 flex items-center gap-3">
              <div className="h-8 w-8 overflow-hidden rounded-full border border-[#c7ad84] bg-[#f9f1d9] p-1 shadow-sm">
                <img
                  src="/flower.png"
                  alt="Flower Icon"
                  className="h-full w-full object-cover select-none pointer-events-none"
                />
              </div>
              <h2 className="font-serif text-2xl sm:text-3xl font-bold tracking-wide text-[#3E3224]">
                New Game
              </h2>
            </div>
            <p className="mb-6 text-xs sm:text-sm text-[#7A6B58] font-inria">
              Choose your difficulty level and stone color.
            </p>

            {/* Difficulty Section */}
            <div className="mb-6">
              <div className="mb-3 flex items-center gap-2 text-sm font-bold text-[#3E3224]">
                <div className="h-5 w-5 overflow-hidden rounded-full border border-[#c7ad84] bg-[#f9f1d9] p-[2px]">
                  <img
                    src="/flower.png"
                    alt="Flower Icon"
                    className="h-full w-full object-cover select-none pointer-events-none"
                  />
                </div>
                <span>Difficulty</span>
              </div>

              <div className="grid grid-cols-3 gap-3">
                {/* Easy Card */}
                <button
                  onClick={() => setDifficulty('easy')}
                  className={`flex flex-col items-center p-4 rounded-2xl border transition-all cursor-pointer ${difficulty === 'easy'
                    ? 'bg-[#2B352C] text-[#FAF0E1] border-[#2B352C] shadow-md'
                    : 'bg-[#FCF6E9] text-[#3E3224] border-[#E3D0B9] hover:bg-[#F3E7D3]'
                    }`}
                >
                  <img
                    src="/modes/easy.png"
                    alt="Easy Mode"
                    className="w-16 h-16 object-contain mb-2"
                  />
                  <span className="font-serif font-bold text-sm">Easy</span>
                  <span className={`text-[10px] mt-0.5 ${difficulty === 'easy' ? 'text-[#FAF0E1]/70' : 'text-[#7A6B58]'}`}>
                    For beginners
                  </span>
                </button>

                {/* Medium Card */}
                <button
                  onClick={() => setDifficulty('medium')}
                  className={`flex flex-col items-center p-4 rounded-2xl border transition-all cursor-pointer ${difficulty === 'medium'
                    ? 'bg-[#2B352C] text-[#FAF0E1] border-[#2B352C] shadow-md'
                    : 'bg-[#FCF6E9] text-[#3E3224] border-[#E3D0B9] hover:bg-[#F3E7D3]'
                    }`}
                >
                  <img
                    src="/modes/medium.png"
                    alt="Medium Mode"
                    className="w-16 h-16 object-contain mb-2"
                  />
                  <span className="font-serif font-bold text-sm">Medium</span>
                  <span className={`text-[10px] mt-0.5 ${difficulty === 'medium' ? 'text-[#FAF0E1]/70' : 'text-[#7A6B58]'}`}>
                    A good challenge
                  </span>
                </button>

                {/* Hard Card */}
                <button
                  onClick={() => setDifficulty('hard')}
                  className={`flex flex-col items-center p-4 rounded-2xl border transition-all cursor-pointer ${difficulty === 'hard'
                    ? 'bg-[#2B352C] text-[#FAF0E1] border-[#2B352C] shadow-md'
                    : 'bg-[#FCF6E9] text-[#3E3224] border-[#E3D0B9] hover:bg-[#F3E7D3]'
                    }`}
                >
                  <img
                    src="/modes/hard_.png"
                    alt="Hard Mode"
                    className="w-16 h-16 object-contain mb-2"
                  />
                  <span className="font-serif font-bold text-sm">Hard</span>
                  <span className={`text-[10px] mt-0.5 ${difficulty === 'hard' ? 'text-[#FAF0E1]/70' : 'text-[#7A6B58]'}`}>
                    For experts
                  </span>
                </button>
              </div>
            </div>

            {/* Stone Color Section */}
            <div className="mb-6">
              <div className="mb-3 flex items-center gap-2 text-sm font-bold text-[#3E3224]">
                <div className="h-5 w-5 overflow-hidden rounded-full border border-[#c7ad84] bg-[#f9f1d9] p-[2px]">
                  <img
                    src="/flower.png"
                    alt="Flower Icon"
                    className="h-full w-full object-cover select-none pointer-events-none"
                  />
                </div>
                <span>Stone Color</span>
              </div>

              <div className="flex items-center gap-8 pl-2">
                {/* Black Stone Option */}
                <button
                  onClick={() => setStoneColor('black')}
                  className={`flex flex-col items-center gap-2 transition-all ${stoneColor === 'black' ? 'scale-105 cursor-pointer' : 'cursor-pointer opacity-60 grayscale-[15%] hover:opacity-80'
                    }`}
                >
                  <div
                    className={`flex h-24 w-24 items-center justify-center rounded-full p-2 shadow-[0_10px_20px_rgba(0,0,0,0.18)] transition-all ${stoneColor === 'black'
                      ? 'ring-4 ring-[#c97f66] bg-[#f2d69c]/30 shadow-[0_0_0_6px_rgba(215,177,95,0.18)]'
                      : 'bg-[#f4e9d5] border border-[#dcc9a3]'
                      }`}
                  >
                    <img
                      src="/stones/blackStone.png"
                      alt="Black Stone"
                      className="h-full w-full rounded-full object-cover"
                    />
                  </div>
                  <span className={`font-serif text-xs font-semibold ${stoneColor === 'black' ? 'text-[#2e261d]' : 'text-[#6c5f50]'}`}>
                    Black
                  </span>
                </button>

                {/* White Stone Option */}
                <button
                  onClick={() => setStoneColor('white')}
                  className={`flex flex-col items-center gap-2 transition-all ${stoneColor === 'white' ? 'scale-105 cursor-pointer' : 'cursor-pointer opacity-60 grayscale-[15%] hover:opacity-80'
                    }`}
                >
                  <div
                    className={`flex h-24 w-24 items-center justify-center rounded-full p-2 shadow-[0_10px_20px_rgba(0,0,0,0.12)] transition-all ${stoneColor === 'white'
                      ? 'ring-4 ring-[#c97f66] bg-[#f8d7cc]/30 shadow-[0_0_0_6px_rgba(201,127,102,0.17)]'
                      : 'bg-[#f4e9d5] border border-[#dcc9a3]'
                      }`}
                  >
                    <img
                      src="/stones/whiteStone.png"
                      alt="White Stone"
                      className="h-full w-full rounded-full object-cover bg-transparent"
                    />
                  </div>
                  <span className={`font-serif text-xs font-semibold ${stoneColor === 'white' ? 'text-[#2e261d]' : 'text-[#6c5f50]'}`}>
                    White
                  </span>
                </button>
              </div>
            </div>
          </div>

          {/* Start Game Button */}
          <button
            onClick={handleStartGame}
            className="mt-2 flex w-full items-center justify-center gap-3 rounded-full bg-[#2B352C] py-3.5 text-sm font-serif font-semibold text-[#FAF0E1] shadow-lg transition-colors hover:bg-[#384439] cursor-pointer"
          >
            <div className="h-5 w-5 overflow-hidden rounded-full border border-[#c7ad84] bg-[#f9f1d9] p-[2px]">
              <img
                src="/flower.png"
                alt="Flower Icon"
                className="h-full w-full object-cover select-none pointer-events-none"
              />
            </div>
            <span>Start Game &rarr;</span>
            <div className="h-5 w-5 overflow-hidden rounded-full border border-[#c7ad84] bg-[#f9f1d9] p-[2px]">
              <img
                src="/flower.png"
                alt="Flower Icon"
                className="h-full w-full object-cover select-none pointer-events-none"
              />
            </div>
          </button>
        </div>

        {/* Right Side: Artwork / Zen Garden Illustration */}
        <div className="hidden md:block md:w-2/5 relative min-h-[420px] overflow-hidden">
          <img
            src="/popups_backg/firstPopUp_Backg.png"
            alt="Zen Garden Landscape"
            className="absolute inset-0 w-full h-full object-cover"
          />
        </div>

      </div>
    </div>
  );
}