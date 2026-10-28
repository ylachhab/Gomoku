import '@fontsource/finger-paint';
import { createBrowserRouter, Navigate, Outlet, RouterProvider, useLocation } from 'react-router-dom';
import Navbar from './components/Navbar';
import Home from './pages/Home';
import Leaderboard from './pages/leaderboard'
import Setting from './pages/Settings'
import Play from './pages/play';
import Auth from './pages/Auth';
import ProtectedRoute from './components/ProtectedRoute';
import Rules from './pages/Rules';

function AppLayout() {
  const { pathname } = useLocation();

  return (
    <div
      style={{ backgroundImage: 'url(/backgrounds/appBackg.png)' }}
      className="min-h-screen bg-cover bg-center bg-no-repeat"
    >
      {pathname !== '/' && <Navbar />}
      <Outlet />
    </div>
  );
}

const router = createBrowserRouter([
  {
    path: '/',
    element: <AppLayout />,
    children: [
      { index: true, element: <Auth /> },
      { path: 'rules', element: <Rules /> },
      {
        element: <ProtectedRoute />,
        children: [
          { path: 'home', element: <Home /> },
          { path: 'settings', element: <Setting /> },
          { path: 'leaderboard', element: <Leaderboard /> },
          { path: 'play', element: <Play /> },
        ],
      },
      { path: '*', element: <Navigate to="/" replace /> },
    ],
  },
]);

export default function App() {
  return <RouterProvider router={router} />;
}
