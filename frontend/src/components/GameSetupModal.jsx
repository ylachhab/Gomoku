import { useEffect, useState } from 'react';
import { FaTimes } from 'react-icons/fa';

export default function GameSetupModal({ isOpen, onClose, onStartGame }) {
  const [difficulty, setDifficulty] = useState('medium'); // 'easy' | 'medium' | 'hard'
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
    <div className="fixed inset-0 z-50 flex items-center justify-center p-4 bg-black/60 backdrop-blur-sm animate-fadeIn">
      {/* Modal Container */}
      <div className="relative w-full max-w-4xl bg-[#F4EBD0] border border-[#D5C3A5] rounded-3xl shadow-2xl overflow-hidden flex flex-col md:flex-row">
        
        {/* Close Button */}
        <button
          onClick={onClose}
          className="absolute top-5 right-5 z-30 text-[#736B5E] hover:text-[#2b2b22] bg-[#E3D0B9]/40 hover:bg-[#E3D0B9] p-2 rounded-full transition-colors cursor-pointer"
        >
          <FaTimes className="text-sm" />
        </button>

        {/* Left Side: Options & Controls */}
        <div className="w-full md:w-3/5 p-6 sm:p-8 flex flex-col justify-between z-10">
          
          <div>
            {/* Header Title */}
            <div className="flex items-center gap-2 mb-1">
              <span className="text-xl">🌸</span>
              <h2 className="font-serif text-2xl sm:text-3xl font-bold text-[#3E3224] tracking-wide">
                New Game
              </h2>
            </div>
            <p className="text-xs sm:text-sm text-[#7A6B58] font-inria mb-6">
              Choose your difficulty level and stone color.
            </p>

            {/* Difficulty Section */}
            <div className="mb-6">
              <div className="flex items-center gap-2 text-sm font-bold text-[#3E3224] mb-3">
                <span>🌸</span>
                <span>Difficulty</span>
              </div>

              <div className="grid grid-cols-3 gap-3">
                {/* Easy Card */}
                <button
                  onClick={() => setDifficulty('easy')}
                  className={`flex flex-col items-center p-4 rounded-2xl border transition-all cursor-pointer ${
                    difficulty === 'easy'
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
                  className={`flex flex-col items-center p-4 rounded-2xl border transition-all cursor-pointer ${
                    difficulty === 'medium'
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
                  className={`flex flex-col items-center p-4 rounded-2xl border transition-all cursor-pointer ${
                    difficulty === 'hard'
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
              <div className="flex items-center gap-2 text-sm font-bold text-[#3E3224] mb-3">
                <span>🌸</span>
                <span>Stone Color</span>
              </div>

              <div className="flex items-center gap-8 pl-2">
                {/* Black Stone Option */}
                <button
                  onClick={() => setStoneColor('black')}
                  className="flex flex-col items-center gap-2 cursor-pointer group"
                >
                  <div
                    className={`w-20 h-20 rounded-full flex items-center justify-center p-1 transition-all ${
                      stoneColor === 'black'
                        ? 'ring-2 ring-amber-600 bg-amber-600/15'
                        : 'border border-transparent'
                    }`}
                  >
                    <img
                      src="/stones/blackStone.png"
                      alt="Black Stone"
                      className="w-full h-full rounded-full object-cover shadow-lg"
                    />
                  </div>
                  <span className="font-serif text-xs font-semibold text-[#3E3224]">Black</span>
                </button>

                {/* White Stone Option */}
                <button
                  onClick={() => setStoneColor('white')}
                  className="flex flex-col items-center gap-2 cursor-pointer group"
                >
                  <div
                    className={`w-20 h-20 rounded-full flex items-center justify-center p-1 transition-all ${
                      stoneColor === 'white'
                        ? 'ring-2 ring-[#A85848] bg-[#A85848]/15'
                        : 'border border-transparent'
                    }`}
                  >
                    <img
                      src="/stones/whiteStone.png"
                      alt="White Stone"
                      className="w-full h-full bg-primary rounded-full object-cover shadow-lg"
                    />
                  </div>
                  <span className="font-serif text-xs font-semibold text-[#3E3224]">White</span>
                </button>
              </div>
            </div>
          </div>

          {/* Start Game Button */}
          <button
            onClick={handleStartGame}
            className="w-full py-3.5 bg-[#2B352C] hover:bg-[#384439] text-[#FAF0E1] font-serif font-semibold text-sm rounded-full shadow-lg transition-colors flex items-center justify-center gap-2 cursor-pointer mt-2"
          >
            <span>🌸</span>
            <span>Start Game &rarr;</span>
            <span>🌸</span>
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