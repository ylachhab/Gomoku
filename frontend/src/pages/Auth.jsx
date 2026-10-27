import { useState } from 'react';
import { FaUser, FaLock, FaEye, FaEyeSlash, FaUserPlus, FaSignInAlt } from 'react-icons/fa';
import { useNavigate } from 'react-router-dom';

const USERNAME_RULE = /^[a-zA-Z0-9_]{3,20}$/;
const API_URL = import.meta.env.VITE_API_URL || 'http://localhost:3001'; // Default to localhost if not set

export default function Auth() {
  const navigate = useNavigate();
  const [isLoginMode, setIsLoginMode] = useState(false);
  const [username, setUsername] = useState('');
  const [password, setPassword] = useState('');
  const [confirmPassword, setConfirmPassword] = useState('');

  const [showPassword, setShowPassword] = useState(false);
  const [showConfirmPassword, setShowConfirmPassword] = useState(false);

  const [error, setError] = useState('');
  const [loading, setLoading] = useState(false);

  const handleSubmit = async (e) => {
    e.preventDefault();
    setError('');

    // Validate username format
    if (!USERNAME_RULE.test(username)) {
      setError('Username must be 3-20 characters: letters, numbers, or _ only.');
      return;
    }

    // Check passwords match when creating account
    if (!isLoginMode && password !== confirmPassword) {
      setError('Passwords do not match.');
      return;
    }

    // Backend rule validation check (8 to 25 characters)
    if (password.length < 8 || password.length > 25) {
      setError('Password must be between 8 and 25 characters.');
      return;
    }

    setLoading(true);

    try {
      // Endpoint mapping: /api/users for registration, /api/login for logging in
      const endpoint = API_URL + (isLoginMode ? '/api/login' : '/api/users');

      const response = await fetch(endpoint, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify({ username, password }),
      });

      const data = await response.json();

      if (!response.ok) {
        throw new Error(data.error || 'Authentication failed.');
      }

      // Success: Save token and user details to localStorage
      localStorage.setItem('username', username);
      localStorage.setItem('token', data.token);
      localStorage.setItem('userId', data.id.toString());

      setLoading(false);
      navigate('/home'); // Adjust redirect route as needed
    } catch (err) {
      setLoading(false);
      setError(err.message || 'An unexpected error occurred.');
    }
  };

  const toggleMode = () => {
    setIsLoginMode(!isLoginMode);
    setError('');
    setPassword('');
    setConfirmPassword('');
  };

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
      {/* Main Container Card - Reduced max-width to eliminate right trailing space */}
      <div className="w-full max-w-[850px] border border-[#E3D0B9] bg-[#F8E7CF]/95 rounded-2xl shadow-xl overflow-hidden flex flex-col md:flex-row">

        {/* Left Side — Form Section */}
        <div className="w-full md:w-[60%] p-6 md:p-8 flex flex-col justify-center">
          <div>
            {/* Header with Cherry Blossom Icon */}
            
            <div className="flex flex-col items-start mb-3">
              <div className="flex items-center gap-3">
                <div className="w-8 h-8 relative">
                  <img
                    src="/flower.png"
                    alt="Flower Icon"
                    className="w-full h-full object-cover select-none pointer-events-none"
                  />
                </div>
                <h2 className="font-serif text-2xl md:text-3xl font-bold text-[#2b2b22] tracking-wide">
                  {isLoginMode ? 'Log In' : 'Create Account'}
                </h2>
              </div>
              <p className="font-inria text-xs md:text-sm text-[#736B5E] mt-1 text-left">
                {isLoginMode
                  ? 'Welcome back! Enter your details to continue.'
                  : 'Create your player profile to save your progress'}
              </p>
            </div>

            <div className="flex items-center justify-start gap-2 mb-4 opacity-60">
              <div className="h-[1px] w-1/2 bg-[#A85848]" />
              <div className="w-5 h-5 relative">
                <img
                  src="/flower.png"
                  alt="Flower Icon"
                  className="w-full h-full object-cover select-none pointer-events-none"
                />
              </div>
              <div className="h-[1px] w-1/2 bg-[#A85848]" />
            </div>

            {/* Form */}
            <form onSubmit={handleSubmit} id="auth-form" className="space-y-3">
              {/* Username Field */}
              <div>
                <label className="font-inria block text-xs font-semibold text-[#4A443A] mb-1">
                  Username
                </label>
                <div className="relative flex items-center">
                  <FaUser className="absolute left-4 text-[#A89A88] text-sm pointer-events-none" />
                  <input
                    type="text"
                    value={username}
                    autoComplete="username"
                    onChange={(e) => setUsername(e.target.value.replace(/[^a-zA-Z0-9_]/g, ''))}
                    placeholder="Enter your username"
                    maxLength={20}
                    required
                    className="w-full pl-11 pr-4 py-2 bg-[#FAF0E1] border border-[#E3D0B9] rounded-full focus:outline-none focus:ring-2 focus:ring-[#3B483B] text-sm text-[#2b2b22] placeholder-[#B5A795]"
                  />
                </div>
              </div>

              {/* Password Field */}
              <div>
                <label className="font-inria block text-xs font-semibold text-[#4A443A] mb-1">
                  Password
                </label>
                <div className="relative flex items-center">
                  <FaLock className="absolute left-4 text-[#A89A88] text-sm pointer-events-none" />
                  <input
                    type={showPassword ? 'text' : 'password'}
                    value={password}
                    autoComplete="current-password"
                    onChange={(e) => setPassword(e.target.value)}
                    placeholder="Enter your password (8-25 chars)"
                    required
                    className="w-full pl-11 pr-11 py-2 bg-[#FAF0E1] border border-[#E3D0B9] rounded-full focus:outline-none focus:ring-2 focus:ring-[#3B483B] text-sm text-[#2b2b22] placeholder-[#B5A795]"
                  />
                  <button
                    type="button"
                    onClick={() => setShowPassword(!showPassword)}
                    className="absolute right-4 text-[#A89A88] hover:text-[#2b2b22] text-sm cursor-pointer"
                  >
                    {showPassword ? <FaEyeSlash /> : <FaEye />}
                  </button>
                </div>
              </div>

              {/* Confirm Password Field (Only in Create Account mode) */}
              {!isLoginMode && (
                <div>
                  <label className="font-inria block text-xs font-semibold text-[#4A443A] mb-1">
                    Confirm Password
                  </label>
                  <div className="relative flex items-center">
                    <FaLock className="absolute left-4 text-[#A89A88] text-sm pointer-events-none" />
                    <input
                      type={showConfirmPassword ? 'text' : 'password'}
                      value={confirmPassword}
                      autoComplete="new-password"
                      onChange={(e) => setConfirmPassword(e.target.value)}
                      placeholder="Confirm your password"
                      required
                      className="w-full pl-11 pr-11 py-2 bg-[#FAF0E1] border border-[#E3D0B9] rounded-full focus:outline-none focus:ring-2 focus:ring-[#3B483B] text-sm text-[#2b2b22] placeholder-[#B5A795]"
                    />
                    <button
                      type="button"
                      onClick={() => setShowConfirmPassword(!showConfirmPassword)}
                      className="absolute right-4 text-[#A89A88] hover:text-[#2b2b22] text-sm cursor-pointer"
                    >
                      {showConfirmPassword ? <FaEyeSlash /> : <FaEye />}
                    </button>
                  </div>
                </div>
              )}

              {/* Error Message */}
              {error && (
                <p className="text-xs font-semibold text-red-700 bg-red-100/60 p-2 rounded-lg text-center border border-red-200">
                  {error}
                </p>
              )}
            </form>
          </div>

          {/* Form Actions */}
          <div className="mt-4">
            <button
              type="submit"
              form="auth-form"
              disabled={loading}
              className="w-full py-2.5 bg-[#3B483B] hover:bg-[#2C382C] text-[#F8E7CF] font-semibold rounded-full shadow-md transition-colors flex items-center justify-center gap-2 text-sm cursor-pointer disabled:opacity-60 disabled:cursor-not-allowed"
            >
              {isLoginMode ? (
                <>
                  <FaSignInAlt className="text-xs" />
                  {loading ? 'Logging in...' : 'Log In '}
                </>
              ) : (
                <>
                  <FaUserPlus className="text-xs" />
                  {loading ? 'Creating...' : 'Create Account'}
                </>
              )}
            </button>

            {/* Mode Switcher */}
            <div className="text-center mt-3 text-xs text-[#61574A]">
              {isLoginMode ? (
                <span>
                  Don't have an account?{' '}
                  <button
                    type="button"
                    onClick={toggleMode}
                    className="font-bold text-[#2b2b22] underline hover:text-[#3B483B] cursor-pointer"
                  >
                    Create Account
                  </button>
                </span>
              ) : (
                <span>
                  Already have an account?{' '}
                  <button
                    type="button"
                    onClick={toggleMode}
                    className="font-bold text-[#2b2b22] underline hover:text-[#3B483B] cursor-pointer"
                  >
                    Log In
                  </button>
                </span>
              )}
            </div>
          </div>
        </div>

        {/* Right Side — Japanese Artwork Image */}
        <div className="hidden md:flex md:w-[40%] relative items-center justify-center overflow-hidden">
          <img
            src="/popups_backg/firstPopUp_Backg.png"
            alt="Japanese Fuji Artwork Background"
            className="w-full h-full object-cover select-none pointer-events-none"
          />
        </div>

      </div>
    </div>
  );
}