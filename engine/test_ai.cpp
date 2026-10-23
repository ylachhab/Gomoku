// engine/test_ai.cpp - headless test bench for the Gomoku AI (no SFML, no window).
//
// Build:
//   g++ -std=c++17 -O3 -Wall -Wextra -Iengine engine/test_ai.cpp engine/src/Rules.cpp engine/src/AI.cpp -o test_ai
// Run:
//   ./test_ai              3 games per opponent
//   ./test_ai 10           10 games per opponent
//   ./test_ai 5 -v         also print every AI move (depth and time)
//   ./test_ai 3 --mirror   also play AI vs AI (information only, not counted)

#include "include/Rules.hpp"
#include "include/AI.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

const int    MIN_DEPTH   = 10;    // subject: the AI must search at least 10 levels
const double MAX_AVG_SEC = 0.5;   // subject: average over half a second = not validated
const int    MAX_PLIES   = 200;   // a game without a winner after this is a failure
const int    FAST_WIN    = 20;    // evaluation sheet: win in under 20 turns = 5/5

// findBestAIMove prints a debug line with std::cout. Hide it while testing.
struct Silence {
    std::ostringstream sink;
    std::streambuf* old;
    Silence() : old(std::cout.rdbuf(sink.rdbuf())) {}
    ~Silence() { std::cout.rdbuf(old); }
};

double secondsSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

// ===========================================================================
// PART 1: tactical positions. The AI must find the right move.
// ===========================================================================

struct Pos { int x, y; };

struct TacticalTest {
    const char* name;
    std::vector<Pos> moves;      // played one after the other, Black first
    std::vector<Pos> expected;   // any of these moves is accepted
};

// Plays the moves with the real rules. Every setup move must be a normal move.
bool setupPosition(Rules& rules, const std::vector<Pos>& moves) {
    for (const auto& m : moves)
        if (rules.applyMove(m.x, m.y) != MOVE_OK)
            return false;
    return true;
}

bool runTacticalTests() {
    // White is always the side to move. Far corner stones are harmless fillers.
    const std::vector<TacticalTest> tests = {
        {"win in one (open four)",
         {{1,1}, {5,5}, {17,1}, {6,5}, {1,17}, {7,5}, {17,17}, {8,5}, {9,17}},
         {{4,5}, {9,5}}},

        {"block a four (one side already closed)",
         {{5,5}, {4,5}, {6,5}, {17,1}, {7,5}, {1,17}, {8,5}},
         {{9,5}}},

        {"block a split four (XX_XX)",
         {{5,5}, {17,1}, {6,5}, {1,17}, {8,5}, {17,17}, {9,5}},
         {{7,5}}},

        {"win beats block (both sides have a four)",
         {{5,7}, {5,5}, {6,7}, {6,5}, {7,7}, {7,5}, {8,7}, {8,5}, {17,17}},
         {{4,5}, {9,5}}},

        {"break a breakable five by capture",
         {{3,5}, {5,7}, {4,5}, {17,1}, {6,5}, {1,17}, {5,6}, {17,17}, {7,5}, {1,1}, {5,5}},
         {{5,4}}},
    };

    printf("PART 1: tactical positions\n");
    bool allOk = true;
    for (const auto& t : tests) {
        Rules rules;
        if (!setupPosition(rules, t.moves)) {
            printf("  [SETUP ERROR] %s (the test position could not be built)\n", t.name);
            allOk = false;
            continue;
        }
        AI ai(rules, rules.getplayer());
        auto t0 = std::chrono::steady_clock::now();
        std::pair<int, int> mv;
        {
            Silence s;
            mv = ai.findBestAIMove();
        }
        double sec = secondsSince(t0);

        bool found = false;
        for (const auto& e : t.expected)
            if (e.x == mv.first && e.y == mv.second)
                found = true;
        bool fast = sec <= MAX_AVG_SEC + 0.05;

        printf("  [%s] %-42s AI played (%d,%d) in %.2fs", found ? "PASS" : "FAIL",
               t.name, mv.first, mv.second, sec);
        if (!found) {
            printf("   expected:");
            for (const auto& e : t.expected)
                printf(" (%d,%d)", e.x, e.y);
        }
        if (!fast)
            printf("   TOO SLOW");
        printf("\n");
        allOk = allOk && found && fast;
    }
    return allOk;
}

// ===========================================================================
// PART 2: full games. The AI plays White against several kinds of opponent.
// ===========================================================================

enum class OppType { Random, Greedy, Mixed, Mirror };

const char* oppName(OppType t) {
    switch (t) {
        case OppType::Random: return "random";
        case OppType::Greedy: return "greedy";
        case OppType::Mixed:  return "mixed";
        default:              return "mirror";
    }
}

// Tries the moves in order. Returns the result of the first legal one.
MoveResult tryMoves(Rules& rules, const std::vector<std::pair<int, int>>& list) {
    for (const auto& m : list) {
        MoveResult r = rules.applyMove(m.first, m.second);
        if (r != MOVE_OCCUPIED && r != MOVE_DOUBLE_THREE)
            return r;
    }
    return MOVE_OCCUPIED;   // nothing playable
}

// The opponent plays Black, like the human in the GUI.
MoveResult opponentTurn(Rules& rules, AI& ai, AI* mirror, OppType type, std::mt19937& rng) {
    if (rules.getPlacedStones().empty()) {            // first move near the center
        std::uniform_int_distribution<int> d(7, 11);
        int x = d(rng);
        int y = d(rng);
        return rules.applyMove(x, y);
    }
    if (type == OppType::Mirror) {
        std::pair<int, int> mv;
        {
            Silence s;
            mv = mirror->findBestAIMove();
        }
        if (mv.first < 0)
            return MOVE_OCCUPIED;
        return rules.applyMove(mv.first, mv.second);
    }

    bool greedy = (type == OppType::Greedy) ||
                  (type == OppType::Mixed && (int)(rng() % 100) >= 30);
    std::vector<std::pair<int, int>> list;
    if (greedy) {
        for (const auto& m : ai.selectCandidates(BLACK, 10))
            list.push_back({m.x, m.y});
    } else {
        list = ai.generateCandidates(2);
        std::shuffle(list.begin(), list.end(), rng);
    }
    MoveResult r = tryMoves(rules, list);
    if (r == MOVE_OCCUPIED) {                          // fallback: any cell near the stones
        list = ai.generateCandidates(2);
        std::shuffle(list.begin(), list.end(), rng);
        r = tryMoves(rules, list);
    }
    return r;
}

struct GameResult {
    bool finished = false;
    bool aiWon = false;
    int aiMoves = 0;
    int measured = 0;        // AI moves that really searched (an instant win has no depth)
    int shallow = 0;         // measured moves below MIN_DEPTH
    int minDepth = 99;
    double depthSum = 0;
    double secSum = 0;
    double secMax = 0;
    std::string note;
};

GameResult playGame(OppType type, unsigned seed, bool verbose) {
    Rules rules;
    AI ai(rules, WHITE);
    std::unique_ptr<AI> mirror;
    if (type == OppType::Mirror)
        mirror = std::make_unique<AI>(rules, BLACK);
    std::mt19937 rng(seed);
    GameResult g;

    for (int ply = 0; ply < MAX_PLIES; ply++) {
        Cell mover = rules.getplayer();
        MoveResult r;

        if (mover == BLACK) {
            r = opponentTurn(rules, ai, mirror.get(), type, rng);
            if (r == MOVE_OCCUPIED) {
                g.note = "opponent has no legal move";
                return g;
            }
        } else {
            auto t0 = std::chrono::steady_clock::now();
            std::pair<int, int> mv;
            {
                Silence s;
                mv = ai.findBestAIMove();
            }
            double sec = secondsSince(t0);
            int depth = ai.getLastDepth();

            if (mv.first < 0) {
                g.note = "AI found no move";
                return g;
            }
            r = rules.applyMove(mv.first, mv.second);
            if (r == MOVE_OCCUPIED || r == MOVE_DOUBLE_THREE) {
                g.note = "AI PLAYED AN ILLEGAL MOVE";
                return g;
            }
            g.aiMoves++;
            g.secSum += sec;
            g.secMax = std::max(g.secMax, sec);
            if (depth > 0) {
                g.measured++;
                g.depthSum += depth;
                g.minDepth = std::min(g.minDepth, depth);
                if (depth < MIN_DEPTH)
                    g.shallow++;
            }
            if (verbose)
                printf("      AI move %2d: (%2d,%2d) depth %2d  %.2fs\n",
                       g.aiMoves, mv.first, mv.second, depth, sec);
        }

        Cell winner = EMPTY;
        if (r == MOVE_WIN_ALIGNMENT || r == MOVE_WIN_CAPTURE)
            winner = mover;
        else if (r == MOVE_WIN_ALIGNMENT_CONFERM)
            winner = rules.getPendingWinner();
        if (winner != EMPTY) {
            g.finished = true;
            g.aiWon = (winner == WHITE);
            return g;
        }
    }
    g.note = "no winner after " + std::to_string(MAX_PLIES) + " moves";
    return g;
}

// A game passes if the AI wins, searches deep enough on average, and is fast enough.
bool gamePasses(const GameResult& g) {
    double avgDepth = g.measured ? g.depthSum / g.measured : MIN_DEPTH;
    double avgSec = g.aiMoves ? g.secSum / g.aiMoves : 0;
    return g.finished && g.aiWon && avgDepth >= MIN_DEPTH && avgSec <= MAX_AVG_SEC;
}

void printGame(OppType type, unsigned seed, const GameResult& g, bool counted) {
    double avgDepth = g.measured ? g.depthSum / g.measured : 0;
    double avgSec = g.aiMoves ? g.secSum / g.aiMoves : 0;
    const char* result = !g.finished ? "NO RESULT" : (g.aiWon ? "AI WON " : "AI LOST");
    printf("  [%s] %-6s seed %-5u %-9s %2d AI moves | depth min %2d avg %4.1f (%d below %d) | time avg %.2fs max %.2fs",
           !counted ? "INFO" : (gamePasses(g) ? "PASS" : "FAIL"),
           oppName(type), seed, result, g.aiMoves,
           g.measured ? g.minDepth : 0, avgDepth, g.shallow, MIN_DEPTH, avgSec, g.secMax);
    if (g.finished && g.aiWon && g.aiMoves >= FAST_WIN)
        printf(" | slow win (%d+ moves)", FAST_WIN);
    if (!g.note.empty())
        printf(" | %s", g.note.c_str());
    printf("\n");
}

} // namespace

int main(int argc, char** argv) {
    int games = 3;
    bool verbose = false;
    bool mirror = false;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "-v") == 0)
            verbose = true;
        else if (std::strcmp(argv[i], "--mirror") == 0)
            mirror = true;
        else if (std::atoi(argv[i]) > 0)
            games = std::atoi(argv[i]);
    }

    bool ok = runTacticalTests();

    printf("\nPART 2: full games (AI = White, opponent = Black)\n");
    std::vector<OppType> opponents = {OppType::Random, OppType::Greedy, OppType::Mixed};
    if (mirror)
        opponents.push_back(OppType::Mirror);

    int played = 0, passed = 0, wins = 0;
    double depthSum = 0, secSum = 0;
    int depthN = 0, moveN = 0, shallow = 0;

    for (OppType type : opponents) {
        bool counted = (type != OppType::Mirror);
        for (int i = 0; i < games; i++) {
            unsigned seed = 1000 + (unsigned)i;
            GameResult g = playGame(type, seed, verbose);
            printGame(type, seed, g, counted);
            if (!counted)
                continue;
            played++;
            if (gamePasses(g))
                passed++;
            if (g.finished && g.aiWon)
                wins++;
            depthSum += g.depthSum;
            depthN += g.measured;
            shallow += g.shallow;
            secSum += g.secSum;
            moveN += g.aiMoves;
        }
    }

    printf("\nSUMMARY\n");
    printf("  games won by the AI : %d / %d\n", wins, played);
    printf("  games fully passed  : %d / %d\n", passed, played);
    printf("  average depth       : %.1f (required: %d)   moves below %d: %d / %d\n",
           depthN ? depthSum / depthN : 0.0, MIN_DEPTH, MIN_DEPTH, shallow, depthN);
    printf("  average time / move : %.2fs (limit: %.1fs)\n",
           moveN ? secSum / moveN : 0.0, MAX_AVG_SEC);

    ok = ok && (passed == played);
    printf("\n%s\n", ok ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return ok ? 0 : 1;
}