import { useState } from 'react';

export default function GameSetupModal({ isOpen, onClose, onNext }) {
    const [difficulty, setDifficulty] = useState('medium');
    const [stoneColor, setStoneColor] = useState('black');

    if (!isOpen) return null;

    const handleSubmit = (e) => {
        e.preventDefault();
        if (onNext) {
            onNext({ difficulty, stoneColor });
        }
        console.log("Starting game with:", { difficulty, stoneColor });
    };

    return (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
            <div className="relative w-full max-w-4xl bg-[#F8E7CF] text-[#2b2b22] rounded-3xl shadow-2xl overflow-hidden grid grid-cols-1 md:grid-cols-12 border border-white/30 animate-in fade-in zoom-in duration-200">

                {/* Close Button */}
                {/* <button
                    onClick={onClose}
                    className="absolute top-5 right-5 z-20 w-8 h-8 rounded-full bg-black/10 hover:bg-black/20 flex items-center justify-center text-lg font-bold transition-colors cursor-pointer"
                >
                    &times;
                </button> */}

                {/* Left Side: Form Content (Spans 7 Columns) */}
                <div className="p-8 md:p-10 md:col-span-7 flex flex-col justify-between z-10">
                    <div>
                        {/* Header */}
                        <div className="flex items-center gap-3 mb-8">
                            <div>
                                <h3 className="font-inria text-2xl md:text-3xl font-bold text-[#2b2b22]">
                                    New Game
                                </h3>
                                <p className="font-inria text-sm text-gray-700 mt-0.5">
                                    Choose your difficulty level and stone color.
                                </p>
                            </div>
                        </div>

                        <form onSubmit={handleSubmit} id="new-game-form">
                            {/* Difficulty Selector */}
                            <div className="mb-6">
                                <label className="font-inria block text-sm font-bold text-[#2b2b22] mb-3 flex items-center gap-2">
                                    <span className="text-emerald-800">♣</span> Difficulty
                                </label>
                                <div className="grid grid-cols-3 gap-3">
                                    {/* Easy */}
                                    <button
                                        type="button"
                                        onClick={() => setDifficulty('easy')}
                                        className={`relative p-3 rounded-2xl border flex flex-col items-center text-center transition-all cursor-pointer ${
                                            difficulty === 'easy'
                                                ? 'bg-[#232C22] text-[#F8E7CF] border-[#232C22] shadow-md scale-105'
                                                : 'bg-[#FDF0DD] border-[#DECAAD] text-[#2b2b22] hover:bg-[#fae6cc]'
                                        }`}
                                    >
                                        <div className="w-9 h-9 mb-2 rounded-full bg-black/5 flex items-center justify-center text-base">
                                            ⛰️
                                        </div>
                                        <span className="font-inria font-bold text-sm">Easy</span>
                                        <span className={`font-inria text-[11px] mt-0.5 ${difficulty === 'easy' ? 'text-gray-300' : 'text-gray-500'}`}>
                                            For beginners
                                        </span>
                                    </button>

                                    {/* Medium */}
                                    <button
                                        type="button"
                                        onClick={() => setDifficulty('medium')}
                                        className={`relative p-3 rounded-2xl border flex flex-col items-center text-center transition-all cursor-pointer ${
                                            difficulty === 'medium'
                                                ? 'bg-[#232C22] text-[#F8E7CF] border-[#232C22] shadow-md scale-105'
                                                : 'bg-[#FDF0DD] border-[#DECAAD] text-[#2b2b22] hover:bg-[#fae6cc]'
                                        }`}
                                    >
                                        {difficulty === 'medium' && (
                                            <span className="absolute -top-2 bg-[#DECAAD] text-[#232C22] text-[10px] px-2 py-0.5 rounded-full font-bold shadow">
                                                ★
                                            </span>
                                        )}
                                        <div className="w-9 h-9 mb-2 rounded-full bg-black/5 flex items-center justify-center text-base">
                                            🏯
                                        </div>
                                        <span className="font-inria font-bold text-sm">Medium</span>
                                        <span className={`font-inria text-[11px] mt-0.5 ${difficulty === 'medium' ? 'text-gray-300' : 'text-gray-500'}`}>
                                            A good challenge
                                        </span>
                                    </button>

                                    {/* Hard */}
                                    <button
                                        type="button"
                                        onClick={() => setDifficulty('hard')}
                                        className={`relative p-3 rounded-2xl border flex flex-col items-center text-center transition-all cursor-pointer ${
                                            difficulty === 'hard'
                                                ? 'bg-[#232C22] text-[#F8E7CF] border-[#232C22] shadow-md scale-105'
                                                : 'bg-[#FDF0DD] border-[#DECAAD] text-[#2b2b22] hover:bg-[#fae6cc]'
                                        }`}
                                    >
                                        <div className="w-9 h-9 mb-2 rounded-full bg-black/5 flex items-center justify-center text-base">
                                            🗻
                                        </div>
                                        <span className="font-inria font-bold text-sm">Hard</span>
                                        <span className={`font-inria text-[11px] mt-0.5 ${difficulty === 'hard' ? 'text-gray-300' : 'text-gray-500'}`}>
                                            For experts
                                        </span>
                                    </button>
                                </div>
                            </div>

                            {/* Stone Color Selector */}
                            <div className="mb-6">
                                <label className="font-inria block text-sm font-bold text-[#2b2b22] mb-3 flex items-center gap-2">
                                    <span className="text-emerald-800">♣</span> Stone Color
                                </label>
                                <div className="flex gap-4">
                                    {/* Black */}
                                    <button
                                        type="button"
                                        onClick={() => setStoneColor('black')}
                                        className={`flex-1 py-3 px-4 rounded-2xl border flex items-center justify-center gap-3 transition-all cursor-pointer ${
                                            stoneColor === 'black'
                                                ? 'bg-[#232C22] text-[#F8E7CF] border-[#232C22] shadow-md'
                                                : 'bg-[#FDF0DD] border-[#DECAAD] text-[#2b2b22] hover:bg-[#fae6cc]'
                                        }`}
                                    >
                                        <div className="w-6 h-6 rounded-full bg-gradient-to-br from-gray-800 to-black border border-gray-600 shadow-inner"></div>
                                        <span className="font-inria font-semibold text-sm">Black</span>
                                    </button>

                                    {/* White */}
                                    <button
                                        type="button"
                                        onClick={() => setStoneColor('white')}
                                        className={`flex-1 py-3 px-4 rounded-2xl border flex items-center justify-center gap-3 transition-all cursor-pointer ${
                                            stoneColor === 'white'
                                                ? 'bg-[#232C22] text-[#F8E7CF] border-[#232C22] shadow-md'
                                                : 'bg-[#FDF0DD] border-[#DECAAD] text-[#2b2b22] hover:bg-[#fae6cc]'
                                        }`}
                                    >
                                        <div className="w-6 h-6 rounded-full bg-gradient-to-br from-white to-gray-200 border border-gray-400 shadow-inner"></div>
                                        <span className="font-inria font-semibold text-sm">White</span>
                                    </button>
                                </div>
                            </div>
                        </form>
                    </div>

                    {/* Start Game Button */}
                    <button
                        type="submit"
                        form="new-game-form"
                        className="w-full py-3.5 bg-[#232C22] text-[#F8E7CF] font-semibold rounded-2xl hover:bg-[#3e4d3e] transition-colors shadow-lg flex items-center justify-center gap-2 cursor-pointer font-inria tracking-wide"
                    >
                        Start Game &rarr;
                    </button>
                </div>

                {/* Right Side: Artwork Illustration (Spans 5 Columns) */}
                <div className="hidden md:flex md:col-span-5 relative justify-end items-center overflow-hidden">
                    <img
                        src="/popups_backg/firstPopUp_Backg.png"
                        alt="Japanese Landscape Artwork"
                        className="h-full w-auto object-cover object-right pointer-events-none select-none"
                    />
                </div>

            </div>
        </div>
    );
}