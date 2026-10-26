import { useState } from 'react';
import { FaUser, FaLock, FaEye, FaEyeSlash, FaUserPlus, FaSignInAlt } from 'react-icons/fa';
import { useNavigate } from 'react-router-dom';

const USERNAME_RULE = /^[a-zA-Z0-9_]{3,20}$/;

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

  const handleSubmit = (e) => {
    e.preventDefault();
    setError('');

    if (!USERNAME_RULE.test(username)) {
      setError('Username must be 3-20 characters: letters, numbers, or _ only.');
      return;
    }

    if (!isLoginMode && password !== confirmPassword) {
      setError('Passwords do not match.');
      return;
    }

    if (password.length < 4) {
      setError('Password must be at least 4 characters.');
      return;
    }

    setLoading(true);

    setTimeout(() => {
      const mockUser = {
        id: Date.now(),
        username: username,
        avatar_url: '/avatars/1.png',
      };

      localStorage.setItem('userId', mockUser.id.toString());
      localStorage.setItem('token', 'mock_demo_token');

      setLoading(false);
      navigate('/home');
    }, 600);
  };

  const toggleMode = () => {
    setIsLoginMode(!isLoginMode);
    setError('');
    setPassword('');
    setConfirmPassword('');
  };

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm p-4">
      {/* Main Container Card */}
      <div className="w-full max-w-4xl  border border-[#E3D0B9] bg-[#F8E7CF]/95 rounded-2xl shadow-xl overflow-hidden flex flex-col md:flex-row">
        
        {/* Left Side — Form Section */}
        <div className="w-full md:w-1/2 p-8 md:p-10 flex flex-col justify-center">
          <div>
            {/* Header with Cherry Blossom Icon */}
            <div className="flex flex-col items-start mb-4">
              <div className="flex items-center gap-3">
                <span className="text-2xl text-[#A85848]">🌸</span>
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

            <div className="flex items-center justify-start gap-2 mb-6 opacity-60">
              <div className="h-[1px] w-1/2 bg-[#A85848]" />
              <span className="text-normal text-[#A85848]">🌸</span>
              <div className="h-[1px] w-1/2 bg-[#A85848]" />
            </div>

            {/* Form */}
            <form onSubmit={handleSubmit} id="auth-form" className="space-y-4">
              {/* Username Field */}
              <div>
                <label className="font-inria block text-xs font-semibold text-[#4A443A] mb-1.5">
                  Username
                </label>
                <div className="relative flex items-center">
                  <FaUser className="absolute left-4 text-[#A89A88] text-sm pointer-events-none" />
                  <input
                    type="text"
                    value={username}
                    onChange={(e) => setUsername(e.target.value.replace(/[^a-zA-Z0-9_]/g, ''))}
                    placeholder="Enter your username"
                    maxLength={20}
                    required
                    className="w-full pl-11 pr-4 py-2.5 bg-[#FAF0E1] border border-[#E3D0B9] rounded-full focus:outline-none focus:ring-2 focus:ring-[#3B483B] text-sm text-[#2b2b22] placeholder-[#B5A795]"
                  />
                </div>
              </div>

              {/* Password Field */}
              <div>
                <label className="font-inria block text-xs font-semibold text-[#4A443A] mb-1.5">
                  Password
                </label>
                <div className="relative flex items-center">
                  <FaLock className="absolute left-4 text-[#A89A88] text-sm pointer-events-none" />
                  <input
                    type={showPassword ? 'text' : 'password'}
                    value={password}
                    onChange={(e) => setPassword(e.target.value)}
                    placeholder="Enter your password"
                    required
                    className="w-full pl-11 pr-11 py-2.5 bg-[#FAF0E1] border border-[#E3D0B9] rounded-full focus:outline-none focus:ring-2 focus:ring-[#3B483B] text-sm text-[#2b2b22] placeholder-[#B5A795]"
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
                  <label className="font-inria block text-xs font-semibold text-[#4A443A] mb-1.5">
                    Confirm Password
                  </label>
                  <div className="relative flex items-center">
                    <FaLock className="absolute left-4 text-[#A89A88] text-sm pointer-events-none" />
                    <input
                      type={showConfirmPassword ? 'text' : 'password'}
                      value={confirmPassword}
                      onChange={(e) => setConfirmPassword(e.target.value)}
                      placeholder="Confirm your password"
                      required
                      className="w-full pl-11 pr-11 py-2.5 bg-[#FAF0E1] border border-[#E3D0B9] rounded-full focus:outline-none focus:ring-2 focus:ring-[#3B483B] text-sm text-[#2b2b22] placeholder-[#B5A795]"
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
          <div className="mt-6">
            <button
              type="submit"
              form="auth-form"
              disabled={loading}
              className="w-full py-3 bg-[#3B483B] hover:bg-[#2C382C] text-[#F8E7CF] font-semibold rounded-full shadow-md transition-colors flex items-center justify-center gap-2 text-sm cursor-pointer disabled:opacity-60 disabled:cursor-not-allowed"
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
            <div className="text-center mt-4 text-xs text-[#61574A]">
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

        {/* Right Side — Japanese Artwork Image (Border Removed) */}
        <div className="hidden md:flex md:w-1/2 relative  items-center justify-center overflow-hidden">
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