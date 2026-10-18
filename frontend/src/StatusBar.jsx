export default function StatusBar({ status, captures, onNewGame }) {
  return (
    <div className="statusbar">
      <div className="status">{status}</div>
      <div>
        Captures - Black: {captures.black} | White: {captures.white}
      </div>
      <button onClick={onNewGame}>New Game</button>
    </div>
  );
}