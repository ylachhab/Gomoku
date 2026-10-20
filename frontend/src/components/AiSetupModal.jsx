import { useState } from 'react';
import {  FaUser } from 'react-icons/fa';


export default function AiSetupModal({ isOpen, onClose, onNext }) {
    const [playerName, setPlayerName] = useState('');
    const [selectedAvatar, setSelectedAvatar] = useState(0);

    if (!isOpen) return null;

    const handleAiSubmit = (e) => {
        e.preventDefault();
         onNext({ playerName, selectedAvatar }); 
        console.log("Starting game with:", { playerName, selectedAvatar });
        // TODO: Navigate to game or start game logic with user settings
    };

    return (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
            <div className="relative w-full max-w-3xl bg-[#F8E7CF] text-[#2b2b22] rounded-3xl shadow-2xl overflow-hidden grid grid-cols-1 md:grid-cols-12 border border-white/30 animate-in fade-in zoom-in duration-200">

                {/* Close Button */}
                <button
                    onClick={onClose}
                    className="absolute top-5 right-5 z-20 w-8 h-8 rounded-full bg-black/10 hover:bg-black/20 flex items-center justify-center text-lg font-bold transition-colors cursor-pointer"
                >
                    &times;
                </button>

                {/* Left Side: Form Content (Spans 7 Columns) */}
                <div className="p-10 md:p-15 md:col-span-7 flex flex-col justify-between z-10">
                    <div>
                        {/* Header with Robot Icon */}
                        <div className="flex items-center gap-6 mb-11">
                            <img
                                src="/icons/greenRobot.png"
                                alt="Robot"
                                className="h-13 w-13 object-contain shrink-0"
                            />

                            <div className="flex flex-col">
                                <h3 className="font-inria text-2xl md:text-3xl font-bold text-[#2b2b22] leading-tight">
                                    Play vs AI
                                </h3>
                                <p className="font-inria text-[16px] text-gray-700 whitespace-nowrap mt-1">
                                    Enter your name and choose a background.
                                </p>
                            </div>
                        </div>

                        <form onSubmit={handleAiSubmit} id="ai-form">
                            {/* Name Input Field */}
                            <div className="mb-6">
                                <label className="font-inria block text-lg font-semibold mb-5">Your Name</label>
                                <div className="relative flex items-center">
                                    {/* User Icon inside Input */}
                                    
                                       <FaUser className="absolute left-3.5 h-5 w-5 text-[#C5AE8D] pointer-events-none"/>
                                        

                                    <input
                                        type="text"
                                        value={playerName}
                                        onChange={(e) => setPlayerName(e.target.value)}
                                        placeholder="Enter your name..."
                                        className="w-full pl-10 pr-4 py-3 w-[484px] h-[55px] bg-[#FDF0DD] border border-[#DECAAD] rounded-2xl focus:outline-none focus:ring-2 focus:ring-[#DECAAD] text-sm text-gray-800 placeholder-[#C5AE8D]"
                                        required
                                    />
                                </div>
                            </div>

                            {/* Avatar Selector */}
                            <div className="mb-6">
                                <label className=" font-inria block text-lg font-semibold mb-5">Your Avatar</label>
                                <div className="flex gap-4">
                                    {[1, 2, 3].map((num, idx) => (
                                        <button
                                            key={idx}
                                            type="button"
                                            onClick={() => setSelectedAvatar(idx)}
                                            className={`relative w-[90px] h-[90px] rounded-full p-0.5 border-2 transition-all cursor-pointer overflow-hidden ${selectedAvatar === idx
                                                    ? 'border-[#232C22] ring-2 ring-white scale-105'
                                                    : 'border-transparent opacity-70 hover:opacity-100'
                                                }`}
                                        >
                                            <img
                                                src={`/avatars/${num}.png`}
                                                alt={`Avatar ${num}`}
                                                className="w-full h-full rounded-full object-cover"
                                            />
                                        </button>
                                    ))}
                                </div>
                            </div>
                        </form>
                    </div>

                    {/* Next Button */}
                    <button
                        type="submit"
                        form="ai-form"
                        className="w-full py-3 bg-[#232C22] text-[#F8E7CF] font-semibold rounded-2xl hover:bg-[#3e4d3e] transition-colors shadow-lg flex items-center justify-center gap-2 cursor-pointer"
                    >
                        Next &rarr;
                    </button>
                </div>

                {/* Right Side: Artwork Illustration */}
                {/* Right Side: Artwork Illustration */}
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