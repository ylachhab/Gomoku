

import '@fontsource/finger-paint';
import { Routes, Route } from 'react-router-dom';
import Navbar from './components/Navbar';
import Home from './pages/Home';
import Leaderboard from './pages/leaderboard'
import Setting from './pages/Settings'
import Play from './pages/play';

function App() {
  return (
    <div 
      style={{ backgroundImage: 'url(/backgrounds/appBackg.png)' }}
      className="min-h-screen bg-cover bg-center bg-no-repeat"
    >
      <Navbar />
      <Routes>
        <Route path="/" element={<Home />} />
        <Route path="/leaderboard" element={<Leaderboard />} />
        <Route path="/settings" element={<Setting />} />
        <Route path="/play" element={<Play />} />

      </Routes>
    </div>
  );
}

export default App;
