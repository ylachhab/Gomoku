import { useState, useRef, useEffect } from 'react';
import { Link, useLocation, useNavigate } from 'react-router-dom';
import { FaUserCircle, FaCog, FaSignOutAlt, FaChevronDown } from 'react-icons/fa';
import { Menu, X } from 'lucide-react';

function Navbar() {
  const location = useLocation();
  const navigate = useNavigate();
  const [dropdownOpen, setDropdownOpen] = useState(false);
  const [mobileMenuOpen, setMobileMenuOpen] = useState(false);
  const [user, setUser] = useState(null);
  const dropdownRef = useRef(null);

  // Fetch user data from backend using userId stored in localStorage
  useEffect(() => {
    const userId = localStorage.getItem('userId');

    if (userId) {
      fetch(`http://localhost:3001/api/users/${userId}`)
        .then((res) => {
          if (!res.ok) throw new Error('Failed to fetch user');
          return res.json();
        })
        .then((data) => {
          setUser(data);
        })
        .catch((err) => {
          console.error('Error fetching user data:', err);
        });
    }
  }, []);

  // Close dropdown when clicking outside
  useEffect(() => {
    const handleClickOutside = (event) => {
      if (dropdownRef.current && !dropdownRef.current.contains(event.target)) {
        setDropdownOpen(false);
      }
    };
    document.addEventListener('mousedown', handleClickOutside);
    return () => document.removeEventListener('mousedown', handleClickOutside);
  }, []);

  const handleLogout = async () => {
    setDropdownOpen(false);
    const token = localStorage.getItem('token');

    try {
      if (token) {
        // Send request to backend to invalidate token session
        await fetch('http://localhost:3001/api/logout', {
          method: 'POST',
          headers: {
            'Content-Type': 'application/json',
            'Authorization': `Bearer ${token}`,
          },
        });
      }
    } catch (error) {
      console.error('Logout error:', error);
    } finally {
      // Clear ONLY token and userId from browser storage
      localStorage.removeItem('token');
      localStorage.removeItem('userId');

      // Redirect user back to auth/login page
      navigate('/', { replace: true });
    }
  };

  const isActive = (path) => location.pathname === path;

  return (
    <nav className="sticky top-0 bg-[#232C22]/95 text-text-light px-5 py-4 z-50">
      {/* Centered container with a maximum width */}
      <div className="relative max-w-8xl mx-auto flex flex-wrap items-center justify-between gap-4">
        
        {/* Left side: Logo & Title */}
        <Link to="/home" onClick={() => setMobileMenuOpen(false)} className="flex items-center gap-2 hover:opacity-90 transition-opacity">
          <img src="/logo.png" alt="Gomoku logo" className="h-10 w-10 object-contain" />
          <span className="font-finger text-xl tracking-wide">GOMOKU</span>
        </Link>

        <button
          type="button"
          onClick={() => setMobileMenuOpen(!mobileMenuOpen)}
          className="inline-flex h-10 w-10 items-center justify-center rounded-md border border-white/15 text-text-light transition-colors hover:bg-white/10 md:hidden"
          aria-label={mobileMenuOpen ? 'Close navigation menu' : 'Open navigation menu'}
          aria-expanded={mobileMenuOpen}
          aria-controls="navbar-menu"
        >
          {mobileMenuOpen ? <X size={22} /> : <Menu size={22} />}
        </button>

        {/* Center/Right side: Nav Links + Profile Dropdown */}
        <div
          id="navbar-menu"
          className={`${mobileMenuOpen ? 'flex' : 'hidden'} absolute left-0 right-0 top-full z-50 w-full flex-col items-stretch gap-4 border-t border-white/15 bg-[#232C22]/95 px-5 pb-4 pt-4 shadow-lg md:static md:flex md:w-auto md:flex-row md:items-center md:gap-8 md:border-0 md:bg-transparent md:p-0 md:shadow-none`}
        >
          
          {/* Nav Links */}
          <div className="flex flex-col items-stretch gap-2 md:flex-row md:items-center md:gap-8 lg:gap-12">
            <Link 
              to="/home" 
              onClick={() => setMobileMenuOpen(false)}
              className={`transition-colors relative py-2 md:py-1 ${isActive('/home') ? 'border-b-2 border-[#A85848]' : 'text-text-light/80'}`}
            >
              Home
            </Link>
            <Link 
              to="/play" 
              onClick={() => setMobileMenuOpen(false)}
              className={`transition-colors relative py-2 md:py-1 ${isActive('/play') ? 'border-b-2 border-[#A85848]' : 'text-text-light/80'}`}
            >
              Play
            </Link>
            <Link 
              to="/leaderboard" 
              onClick={() => setMobileMenuOpen(false)}
              className={`transition-colors relative py-2 md:py-1 ${isActive('/leaderboard') ? 'border-b-2 border-[#A85848]' : 'text-text-light/80'}`}
            >
              Leaderboard
            </Link>
            <Link
              to="/rules"
              onClick={() => setMobileMenuOpen(false)}
              className={`transition-colors relative py-2 md:py-1 ${isActive('/rules') ? 'border-b-2 border-[#A85848]' : 'text-text-light/80'}`}
            >
              Rules
            </Link>
          </div>

          {/* User Profile Dropdown */}
          <div className="relative" ref={dropdownRef}>
            <button
              onClick={() => setDropdownOpen(!dropdownOpen)}
              className="flex items-center gap-2 bg-[#232C22] hover:bg-[#2C382C] px-3.5 py-1.5 rounded-full border border-white/10 transition-colors cursor-pointer"
            >
              {user?.avatar_url ? (
                <img 
                  src={user.avatar_url} 
                  alt="Profile Avatar" 
                  className="h-6 w-6 rounded-full object-cover" 
                />
              ) : (
                <FaUserCircle className="text-xl text-[#E8D6BC]" />
              )}

              <span className="font-inria text-sm font-medium">
                {user?.username || 'Player'}
              </span>
              <FaChevronDown className={`text-xs transition-transform ${dropdownOpen ? 'rotate-180' : ''}`} />
            </button>

            {/* Dropdown Menu */}
            {dropdownOpen && (
              <div className="absolute right-0 mt-2 w-48 bg-[#FAF0E1] text-[#2b2b22] rounded-xl shadow-xl border border-[#E3D0B9] py-2 z-50">
                <Link
                  to="/settings"
                  onClick={() => setDropdownOpen(false)}
                  className="flex items-center gap-3 px-4 py-2.5 text-sm hover:bg-[#E8D6BC]/50 transition-colors"
                >
                  <FaCog className="text-[#A85848]" />
                  <span>Settings</span>
                </Link>
                
                <div className="h-[1px] bg-[#E3D0B9] my-1" />

                <button
                  onClick={handleLogout}
                  className="w-full flex items-center gap-3 px-4 py-2.5 text-sm text-red-700 hover:bg-red-100/50 transition-colors text-left cursor-pointer"
                >
                  <FaSignOutAlt />
                  <span>Logout</span>
                </button>
              </div>
            )}
          </div>

        </div>

      </div>
    </nav>
  );
}

export default Navbar;
