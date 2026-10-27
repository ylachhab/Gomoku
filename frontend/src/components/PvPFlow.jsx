import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import PvPSetupModal from './PvPSetupModal';
import BackgroundSetupModal from './BackgroundSetupModal';

export default function PvPFlow({ isOpen, onClose }) {
  const navigate = useNavigate();
  const [step, setStep] = useState('pvp-setup'); // 'pvp-setup' | 'background'
  const [gameSettings, setGameSettings] = useState({
    firstPlayerName: '',
    secondPlayerName: '',
    firstSelectedAvatar: 0,
    secondSelectedAvatar: 1,
    selectedBackground: 0,
  });

  if (!isOpen) return null;

  const handlePvPSetupNext = (data) => {
    setGameSettings((prev) => ({ ...prev, ...data }));
    setStep('background');
  };

  const handleBackgroundSubmit = (data) => {
    const finalSettings = { ...gameSettings, ...data };
    console.log('Starting Local PvP Game with:', finalSettings);
    navigate('/play', {
      state: {
        mode: 'pvp',
        firstPlayerName: gameSettings.firstPlayerName || 'Player 1',
        secondPlayerName: gameSettings.secondPlayerName || 'Player 2',
        firstSelectedAvatar: gameSettings.firstSelectedAvatar || 0,
        secondSelectedAvatar: gameSettings.secondSelectedAvatar || 1,
        selectedBackground: data.selectedBackground || 0,
      },
    });
    handleClose();
  };

  const handleClose = () => {
    setStep('pvp-setup'); // Reset step state for next open
    onClose();
  };

  const handleBack = () => {
    setStep('pvp-setup');
  };

  if (step === 'pvp-setup') {
    return (
      <PvPSetupModal
        isOpen={true}
        onClose={handleClose}
        onNext={handlePvPSetupNext}
      />
    );
  }

  return (
    <BackgroundSetupModal
      isOpen={true}
      onClose={handleClose}
      onBack={handleBack}
      onSubmit={handleBackgroundSubmit}
    />
  );
}