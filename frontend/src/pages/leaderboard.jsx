import { useState, useEffect } from "react";
import { Link } from "react-router-dom";
import { ArrowRight, Bot, Trophy } from "lucide-react";
import axios from "axios";

const badgeMapping = {
  1: "/achivements/top1.png",
  2: "/achivements/top2.png",
  3: "/achivements/top3.png",
};

export default function Leaderboard() {
  const [leaderboardData, setLeaderboardData] = useState([]);
  const [status, setStatus] = useState("loading");
  const [retryCount, setRetryCount] = useState(0);

  useEffect(() => {
    const controller = new AbortController();
    const fetchLeaderboardData = async () => {
      try {
        const response = await axios.get("/api/leaderboard", {
          signal: controller.signal,
        });
        setLeaderboardData(response.data);
        setStatus("success");
      } catch (error) {
        if (!axios.isCancel(error)) setStatus("error");
      }
    };
    fetchLeaderboardData();
    return () => controller.abort();
  }, [retryCount]);

  return (
    <main className="relative min-h-[calc(100vh-73px)] overflow-hidden bg-[#F5E6D0] px-4 py-10 text-[#232C22] sm:px-6 md:py-16">
      <div
        className="pointer-events-none absolute inset-0 select-none"
        aria-hidden="true"
      >
        <img
          src="/backgrounds/appBackg.png"
          alt=""
          className="h-full w-full object-cover opacity-40"
        />
      </div>
      <div className="relative mx-auto w-full max-w-6xl">
        <header className="mb-8 flex flex-col justify-between gap-6 sm:mb-10 md:flex-row md:items-end">
          <div className="max-w-2xl">
            <div className="mb-4 inline-flex items-center gap-2 rounded-full border border-[#82463C]/20 bg-[#F8E7CF]/80 px-3 py-1.5 text-xs font-semibold uppercase tracking-[0.16em] text-[#82463C]">
              <Trophy size={14} aria-hidden="true" /> The best on the board
            </div>
            <h1 className="font-inria text-4xl font-bold tracking-tight sm:text-5xl md:text-6xl">
              Leaderboard
            </h1>
            <p className="mt-4 font-inria text-xl text-[#5E3827] sm:text-2xl">
              Every move counts.
            </p>
            <p className="mt-2 max-w-lg text-sm leading-relaxed text-[#625849] sm:text-base">
              Play smart, challenge the AI, and climb the ranks. See how your
              best score stacks up against the Gomoku community.
            </p>
          </div>
          <Link
            to="/play"
            className="inline-flex w-fit shrink-0 items-center justify-center gap-3 rounded-full bg-[#232C22] px-6 py-3 text-sm font-semibold text-[#F8E7CF] shadow-md transition-colors hover:bg-[#3e4d3e] focus-visible:outline focus-visible:outline-2 focus-visible:outline-offset-4 focus-visible:outline-[#232C22]"
          >
            Make your move <ArrowRight size={17} aria-hidden="true" />
          </Link>
        </header>

        <section
          aria-labelledby="rankings-title"
          className="overflow-hidden rounded-3xl border border-white/60 bg-[#FCF1E0]/95 shadow-xl backdrop-blur-md"
        >
          <div className="flex flex-wrap items-center justify-between gap-4 border-b border-[#232C22]/10 px-5 py-5 sm:px-8 sm:py-6">
            <div className="flex items-center gap-3">
              <div className="flex h-11 w-11 shrink-0 items-center justify-center rounded-2xl bg-[#232C22] text-[#F8E7CF]">
                <Bot size={23} aria-hidden="true" />
              </div>
              <div>
                <h2
                  id="rankings-title"
                  className="font-inria text-xl font-bold"
                >
                  Player vs AI
                </h2>
                <p className="mt-0.5 text-xs text-[#625849] sm:text-sm">
                  Unassisted games. Your best score.
                </p>
              </div>
            </div>
            <span className="rounded-full border border-[#232C22]/15 px-3 py-1 text-xs font-medium text-[#625849]">
              All-time top 10
            </span>
          </div>

          {status === "loading" && (
            <div
              role="status"
              className="px-6 py-20 text-center text-[#625849]"
            >
              <span
                aria-hidden="true"
                className="mx-auto mb-4 block h-7 w-7 rounded-full border-2 border-[#232C22]/15 border-t-[#232C22] motion-safe:animate-spin"
              />
              Setting up the rankings…
            </div>
          )}
          {status === "error" && (
            <div role="alert" className="px-6 py-16 text-center">
              <p className="font-inria text-xl font-bold">
                The rankings couldn’t load.
              </p>
              <p className="mt-2 text-sm text-[#625849]">
                Give it another try to see who’s leading.
              </p>
              <button
                type="button"
                onClick={() => {
                  setStatus("loading");
                  setRetryCount((count) => count + 1);
                }}
                className="mt-5 rounded-full bg-[#232C22] px-5 py-2 text-sm text-[#F8E7CF] hover:bg-[#3e4d3e] focus-visible:outline focus-visible:outline-2 focus-visible:outline-offset-4 focus-visible:outline-[#232C22]"
              >
                Try again
              </button>
            </div>
          )}
          {status === "success" && leaderboardData.length === 0 && (
            <div className="px-6 py-16 text-center">
              <Trophy
                className="mx-auto mb-4 text-[#82463C]"
                size={32}
                aria-hidden="true"
              />
              <h3 className="font-inria text-2xl font-bold">
                The board is yours to begin.
              </h3>
              <p className="mx-auto mt-2 max-w-sm text-sm leading-relaxed text-[#625849]">
                Finish an unassisted game against the AI to put your first score
                on the leaderboard.
              </p>
            </div>
          )}
          {status === "success" && leaderboardData.length > 0 && (
            <div
              tabIndex={0}
              role="region"
              aria-label="Player rankings, scroll to see all results"
              className="custom-scrollbar max-h-[560px] overflow-auto px-3 pb-3 focus-visible:outline focus-visible:outline-2 focus-visible:outline-inset focus-visible:outline-[#82463C] sm:px-5"
              // className="max-h-[560px] overflow-auto  px-3 pb-3 focus-visible:outline focus-visible:outline-2 focus-visible:outline-inset focus-visible:outline-[#82463C] sm:px-5"
            >
              <table className="w-full min-w-[540px] border-separate border-spacing-y-2 text-left">
                <caption className="sr-only">
                  Top 10 players ranked by best score, then wins, then fewest
                  games.
                </caption>
                <thead className="sticky top-0 z-10 bg-[#FCF1E0] text-xs uppercase tracking-wider text-[#625849]">
                  <tr>
                    <th scope="col" className="w-16 px-3 py-4 text-center">
                      Place
                    </th>
                    <th scope="col" className="px-4 py-4">
                      Player
                    </th>
                    <th scope="col" className="px-4 py-4 text-right">
                      Best score
                    </th>
                    <th scope="col" className="px-4 py-4 text-right">
                      Games
                    </th>
                    <th scope="col" className="w-20 px-3 py-4 text-center">
                      Badge
                    </th>
                  </tr>
                </thead>
                <tbody>
                  {leaderboardData.map((player, index) => {
                    const rank = index + 1;
                    return (
                      <tr
                        key={player.id ?? player.username}
                        className={`transition-colors ${player.isUser ? "bg-[#232C22] text-[#F8E7CF]" : rank === 1 ? "bg-[#EBD8B6]/65 hover:bg-[#EBD8B6]" : "hover:bg-[#EBD8B6]/40"}`}
                      >
                        <td className="rounded-l-2xl px-3 py-3 text-center font-inria text-lg font-bold tabular-nums">
                          {String(rank).padStart(2, "0")}
                        </td>
                        <th scope="row" className="px-4 py-3">
                          <div className="flex items-center gap-3">
                            <img
                              src={player.avatar_url || "/avatars/1.png"}
                              onError={(event) => {
                                event.currentTarget.onerror = null;
                                if (
                                  !event.currentTarget.src.endsWith(
                                    "/avatars/1.png",
                                  )
                                )
                                  event.currentTarget.src = "/avatars/1.png";
                              }}
                              alt=""
                              className="h-11 w-11 shrink-0 rounded-full border-2 border-white/70 object-cover shadow-sm sm:h-12 sm:w-12"
                            />
                            <span
                              className="max-w-[180px] truncate font-inria text-base sm:text-lg"
                              title={player.username}
                            >
                              {player.username}
                            </span>
                            {player.isUser && (
                              <span className="text-xs font-normal opacity-75">
                                You
                              </span>
                            )}
                          </div>
                        </th>
                        <td className="px-4 py-3 text-right font-inria text-xl font-bold tabular-nums">
                          {player.best_score}
                        </td>
                        <td className="px-4 py-3 text-right text-sm tabular-nums">
                          {player.games}
                        </td>
                        <td className="rounded-r-2xl px-3 py-3 text-center">
                          {badgeMapping[rank] ? (
                            <img
                              src={badgeMapping[rank]}
                              alt={`Place ${rank} award`}
                              className="mx-auto h-12 w-12 object-contain drop-shadow-sm"
                            />
                          ) : (
                            <span className="opacity-40" aria-label="No badge">
                              —
                            </span>
                          )}
                        </td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
            </div>
          )}
          <p className="border-t border-[#232C22]/10 px-5 py-4 text-xs leading-relaxed text-[#625849] sm:px-8">
            Ranked by best score. Ties are decided by most wins, then fewest
            games played.
          </p>
        </section>
        <p className="mt-5 text-center font-inria text-sm italic text-[#5E3827]/80">
          Five stones. Endless possibilities. One move closer to the top.
        </p>
      </div>
    </main>
  );
}
