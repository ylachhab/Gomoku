import { useState } from 'react';
import AiSetupModal from './AiSetupModal';
import BackgroundSetupModal from './BackgroundSetupModal';

export default function PlayVsAiFlow({ isOpen, onClose }) {
  const [step, setStep] = useState('ai-setup'); // 'ai-setup' | 'background'
  const [gameSettings, setGameSettings] = useState({
    playerName: '',
    selectedAvatar: 0,
    selectedBackground: 0,
  });

  if (!isOpen) return null;

  const handleAiSetupNext = (data) => {
    setGameSettings((prev) => ({ ...prev, ...data }));
    setStep('background');
  };

  const handleBackgroundSubmit = (data) => {
    const finalSettings = { ...gameSettings, ...data };
    console.log('Starting game with:', finalSettings);
    navigate('/play', {
    state: {
      mode: 'ai',
      playerName: gameSettings.playerName || 'Player 1',
      selectedAvatar: gameSettings.selectedAvatar || 0,
      selectedBackground: data.selectedBackground || 0,
    }
  });
    // TODO: navigate to the actual game screen with finalSettings
    onClose();
  };

  const handleClose = () => {
    setStep('ai-setup'); // reset for next time it's opened
    onClose();
  };

  if (step === 'ai-setup') {
    return (
      <AiSetupModal
        isOpen={true}
        onClose={handleClose}
        onNext={handleAiSetupNext}
      />
    );
  }

  return (
    <BackgroundSetupModal
      isOpen={true}
      onClose={handleClose}
      onSubmit={handleBackgroundSubmit}
    />
  );
}