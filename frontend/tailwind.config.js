export default {
  content: [
    "./index.html",
    "./src/**/*.{js,ts,jsx,tsx}",
  ],
  theme: {
    extend: {
      colors: {
        primary: 'var(--color-primary)',
        'primary-hover': 'var(--color-primary-hover)',
        card: 'var(--color-card)',
        accent: 'var(--color-accent)',
        board: 'var(--color-board)',
        text: 'var(--color-text)',
        'text-light': 'var(--color-text-light)',
        page: 'var(--color-page)',
      },
      fontFamily: {
        finger: ['"Finger Paint"', 'cursive'],
        arya: ['Arya', 'sans-serif'],
        inria: ['"Inria Serif"', 'serif'],
      },
    },
  },
  plugins: [],
}