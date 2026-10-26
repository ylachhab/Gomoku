import '@fontsource/finger-paint';
import { Routes, Route, useLocation } from 'react-router-dom';
import Navbar from './components/Navbar';
import Home from './pages/Home';
import Leaderboard from './pages/leaderboard';
import Play from './pages/play';
import Auth from './pages/Auth';

function App() {
  const location = useLocation();
  const isAuthPage = location.pathname === '/';

  return (
    <div 
      style={ {backgroundImage: 'url(/backgrounds/appBackg.png)' }}
      className={`min-h-screen bg-cover bg-center bg-no-repeat`}
    >
      {/* Hide Navbar on the Auth page */}
      {!isAuthPage && <Navbar />}

      <Routes>
        <Route path="/" element={<Auth />} />
        <Route path="/home" element={<Home />} />
        <Route path="/leaderboard" element={<Leaderboard />} />
        <Route path="/play" element={<Play />} />
      </Routes>
    </div>
  );
}

export default App;