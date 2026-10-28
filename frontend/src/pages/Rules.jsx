import { Link } from "react-router-dom";

const focusStyle =
  "focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-accent focus-visible:ring-offset-4 focus-visible:ring-offset-card";

function RuleCard({ number, title, children }) {
  return (
    <section
      aria-labelledby={`rule-${number}`}
      className="rounded-2xl border border-[#DCC5A4] bg-[#FFF8EB]/75 p-5 sm:p-7"
    >
      <div className="mb-4 flex items-center gap-3">
        <span
          aria-hidden="true"
          className="flex h-9 w-9 shrink-0 items-center justify-center rounded-full bg-primary font-arya text-lg font-bold text-text-light"
        >
          {number}
        </span>
        <h2
          id={`rule-${number}`}
          className="font-inria text-xl font-bold text-primary"
        >
          {title}
        </h2>
      </div>
      <div className="space-y-4 text-sm leading-7 sm:text-base">{children}</div>
    </section>
  );
}

export default function Rules() {
  return (
    <main className="min-h-[calc(100vh-73px)] px-4 py-8 text-text sm:px-6 sm:py-12">
      <div className="mx-auto max-w-5xl rounded-3xl border border-[#B58C5E]/70 bg-card/95 p-5 shadow-xl sm:p-9">
        <header className="mx-auto mb-8 max-w-2xl text-center">
          <p className="mb-3 font-arya text-sm font-bold uppercase tracking-[0.25em] text-accent">
            The player’s guide
          </p>
          <h1 className="font-finger text-4xl text-primary sm:text-5xl">
            How to play
          </h1>
          <p className="mt-4 font-inria text-lg">
            Five stones. A clever capture. Your next winning move.
          </p>
          <p className="mt-3 text-sm leading-6">
            Our Gomoku uses captures and a double-three restriction. Learn the
            basics, then look out for the twists that can change a game.
          </p>
          <div className="mt-6 flex flex-wrap justify-center gap-2 text-xs font-semibold text-primary">
            {["19 × 19 board", "5+ in a row", "10 captured stones"].map(
              (text) => (
                <span
                  key={text}
                  className="rounded-full border border-[#DCC5A4] bg-[#FFF8EB] px-4 py-2"
                >
                  {text}
                </span>
              ),
            )}
          </div>
        </header>

        <div className="grid gap-5 md:grid-cols-2">
          <RuleCard number="1" title="Take your turn">
            <p>
              Black plays first. Take turns placing one stone of your color on
              an empty intersection of the 19 × 19 board.
            </p>
            <p>
              Place stones on the crossing lines, not inside the squares. Once
              placed, a stone stays there unless it is captured.
            </p>
            <p className="rounded-xl bg-primary/5 px-4 py-3 text-primary text-[#5F3926]">
              <strong>An occupied intersection cannot be played on.</strong>
            </p>
          </RuleCard>

          <RuleCard number="2" title="Build a winning line">
            <p>
              Connect <strong>five or more aligned stones</strong> of your color
              horizontally, vertically, or diagonally.
            </p>
            <img
              src="/rules/five_stones.png"
              alt="Five black stones in a horizontal row. The stone marked in terracotta completes the line."
              className="mx-auto rounded-xl border border-[#B58C5E]/50 shadow-inner sm:max-w-[280px]"
            />
            <p>
              A line wins when the opponent has no saving capture. See rule 5
              for the endgame exception.
            </p>
          </RuleCard>

          <RuleCard number="3" title="Capture a pair">
            <p>
              Place a stone to flank{" "}
              <strong>exactly two adjacent opponent stones</strong> between your
              stones. Captures work horizontally, vertically, and diagonally.
            </p>
            <div className="grid grid-rows-2 gap-3">
              <figure>
                <figcaption className="mb-2 text-center text-xs font-semibold">
                  Before your move
                </figcaption>
                <img
                  src="/rules/before_capture.png"
                  alt="Five black stones in a horizontal row. The stone marked in terracotta completes the line."
                  className="mx-auto rounded-xl border border-[#B58C5E]/50 shadow-inner sm:max-w-[280px]"
                />
              </figure>
              <figure>
                <figcaption className="mb-2 text-center text-xs font-semibold">
                  After your move
                </figcaption>
                <img
                  src="/rules/after_capture.png"
                  alt="Five black stones in a horizontal row. The stone marked in terracotta completes the line."
                  className="mx-auto rounded-xl border border-[#B58C5E]/50 shadow-inner sm:max-w-[280px]"
                />
              </figure>
            </div>
            <p>
              Remove the captured pair. Those empty intersections can be played
              on again. You cannot capture a single stone or a continuous group
              of three or more as one group.
            </p>
            <p className="rounded-xl bg-primary/5 px-4 py-3 text-primary">
              Captures happen when the capturing player places a stone. Moving
              into a flanked position does not automatically capture your own
              pair.
            </p>
          </RuleCard>

          <RuleCard number="4" title="Win through captures">
            <p>
              You can also win by capturing{" "}
              <strong>10 opponent stones: five pairs</strong>. You do not need a
              five-in-a-row.
            </p>
            <div className="rounded-xl bg-primary px-5 py-6 text-center text-text-light">
              <p className="font-finger text-4xl">5 pairs = 10 stones</p>
              <p className="mt-3 text-sm">
                Every captured pair brings you closer.
              </p>
            </div>
            <p>
              One move can capture multiple separate pairs in different
              directions. Each captured pair counts toward your total.
            </p>
          </RuleCard>

          <RuleCard number="5" title="A five can still be broken">
            <p>
              If your opponent can break your winning line by capturing a pair,
              they get their next move to do it. If they break it and no winning
              line remains, play continues; otherwise, you win.
            </p>
            <p>
              There is another saving capture: if your opponent has already
              captured <strong>eight of your stones</strong> and can take one
              more pair, they can win by capture on that reply.
            </p>
            <p className="rounded-xl border-l-4 border-accent bg-accent/5 px-4 py-3">
              If no saving capture is possible, the alignment wins immediately.
            </p>
          </RuleCard>

          <RuleCard number="6" title="No double-threes">
            <p>
              A <strong>free-three</strong> is three stones that can become four
              consecutive stones with both ends open. It may be straight or
              contain a gap.
            </p>
            <img
              src="/rules/double_free_three.png"
              alt="Five black stones in a horizontal row. The stone marked in terracotta completes the line."
              className="mx-auto rounded-xl border border-[#B58C5E]/50 shadow-inner sm:max-w-[280px]"
            />
            <p>
              For either color, a move that creates two simultaneous free-threes
              is forbidden. The example above creates one across and one down.
            </p>
            <p className="rounded-xl border-l-4 border-accent bg-accent/5 px-4 py-3">
              <strong>The exception:</strong> creating a double-three through a
              move that captures an opponent’s pair is allowed.
            </p>
          </RuleCard>
        </div>

        <footer className="mt-8 flex flex-col items-center justify-between gap-4 rounded-2xl bg-primary px-6 py-6 text-text-light sm:flex-row">
          <div>
            <h2 className="font-inria text-xl font-bold">
              Ready for your first move?
            </h2>
            <p className="mt-1 text-sm text-text-light/80">
              Build your line. Watch your pairs.
            </p>
          </div>
          <Link
            to="/play"
            className={`shrink-0 rounded-full bg-card px-7 py-3 text-sm font-bold text-primary transition-colors hover:bg-[#E8D6BC] ${focusStyle}`}
          >
            Start playing <span aria-hidden="true">→</span>
          </Link>
        </footer>
      </div>
    </main>
  );
}
