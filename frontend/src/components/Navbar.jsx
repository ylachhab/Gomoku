import { Link } from 'react-router-dom';

function Navbar() {
  return (
    <nav className="bg-[#232C22]/95 text-text-light px-5 py-4">
      {/* Centered container with a maximum width */}
      <div className="max-w-8xl mx-auto flex items-center justify-between">
        <div className="flex items-center gap-2">
          <img src="/logo.png" alt="Gomoku logo" className="h-10 w-10 object-contain" />
          <span className="font-finger text-xl tracking-wide">GOMOKU</span>
        </div>

        <div className="flex items-center gap-16">
          <Link to="/" className="hover:text-white   transition-colors">Home</Link>
          <Link to="/play" className="hover:text-white   transition-colors">Play</Link>
          <Link to="/leaderboard" className="hover:text-white   transition-colors">Leaderboard</Link>
          <Link to="/settings" className="hover:text-white   transition-colors">Settings</Link>
        </div>
      </div>
    </nav>
  );
}

export default Navbar;