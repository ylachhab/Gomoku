import { useState } from 'react';

export default function BackgroundSetupModal({ isOpen, onClose, onSubmit }) {
    const [selectedBackground, setSelectedBackground] = useState(0);

    if (!isOpen) return null;

    const handleAiSubmit = (e) => {
        e.preventDefault();
        onSubmit?.({ selectedBackground });
    };

    return (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
            <div className="relative w-full max-w-4xl bg-[#F8E7CF] text-[#2b2b22] rounded-3xl shadow-2xl overflow-hidden grid grid-cols-1 md:grid-cols-12 border border-white/30 animate-in fade-in zoom-in duration-200">

                {/* Close Button */}
                <button
                    onClick={onClose}
                    type="button"
                    className="absolute top-5 right-5 z-20 w-8 h-8 rounded-full bg-black/10 hover:bg-black/20 flex items-center justify-center text-lg font-bold transition-colors cursor-pointer"
                >
                    &times;
                </button>

                {/* Left Side: Form Content (Spans 8 Columns) */}
                <div className="p-8 md:p-10 md:col-span-8 flex flex-col justify-between z-10">
                    <div>
                        {/* Header with Robot Icon */}
                        <div className="flex items-center gap-4 mb-6">
                            <img
                                src="/icons/greenRobot.png"
                                alt="Robot"
                                className="h-13 w-13 object-contain shrink-0"
                            />

                            <div className="flex flex-col">
                                <h3 className="font-inria text-2xl md:text-3xl font-bold text-[#2b2b22] leading-tight">
                                    Board Background
                                </h3>
                                <p className="font-inria text-lg  text-gray-700 whitespace-nowrap mt-1">
                                    Choose a background for your board.
                                </p>
                            </div>
                        </div>

                        <form onSubmit={handleAiSubmit} id="ai-form">
                            {/* Background Grid Selector */}
                            <div className="mb-6">
                                <label className="font-inria block text-lg font-semibold mb-5">
                                    Choose a Background
                                </label>
                                <div className="grid grid-cols-3 gap-3 md:gap-4">
                                    {[1, 2, 3, 4, 5, 6].map((num, idx) => (
                                        <button
                                            key={idx}
                                            type="button"
                                            onClick={() => setSelectedBackground(idx)}
                                            className={`relative w-full aspect-[16/10] rounded-2xl p-0.5 border-2 transition-all cursor-pointer overflow-hidden ${
                                                selectedBackground === idx
                                                    ? 'border-[#232C22] ring-2 ring-white scale-105 z-10 shadow-md'
                                                    : 'border-transparent opacity-75 hover:opacity-100'
                                            }`}
                                        >
                                            <img
                                                src={`/backgrounds/${num}.png`}
                                                alt={`Background ${num}`}
                                                className="w-full h-full rounded-xl object-cover"
                                            />
                                        </button>
                                    ))}
                                </div>
                            </div>
                        </form>
                    </div>

                    {/* Start Game Button */}
                    <button
                        type="submit"
                        form="ai-form"
                        className="w-full py-3 bg-[#232C22] text-[#F8E7CF] font-semibold rounded-2xl hover:bg-[#3e4d3e] transition-colors shadow-lg flex items-center justify-center gap-2 cursor-pointer"

                    >
                        Start Game &rarr;
                    </button>
                </div>

                {/* Right Side: Artwork Illustration (Spans 4 Columns) */}
                <div className="hidden md:flex md:col-span-4 relative justify-end items-center overflow-hidden">
                    <img
                        src="/popups_backg/secondPopup_Back.png"
                        alt="Japanese Landscape Artwork"
                        className=" w-auto object-cover object-right pointer-events-none select-none"
                    />
                </div>

            </div>
        </div>
    );
}