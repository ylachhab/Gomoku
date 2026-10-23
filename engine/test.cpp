// engine/test_rules.cpp - headless test of the game RULES (no SFML, no AI).
//
// Build:  g++ -std=c++17 -Wall -Wextra -Iengine engine/test_rules.cpp engine/src/Rules.cpp -o test_rules
// Run:    ./test_rules
//
// Part A: basic rules that must work (sanity).
// Part B: rules I suspect are NOT handled correctly yet. "BUG CONFIRMED" = your code
//         fails the rule of the subject. "OK" = it is already handled.
// Every position is played with Rules::applyMove, exactly like the GUI does.

#include "include/Rules.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace {

struct Pos { int x, y; };
typedef std::vector<Pos> Moves;

const char* resultName(MoveResult r) {
    switch (r) {
        case MOVE_OK:                   return "MOVE_OK";
        case MOVE_OCCUPIED:             return "MOVE_OCCUPIED";
        case MOVE_DOUBLE_THREE:         return "MOVE_DOUBLE_THREE";
        case MOVE_WIN_ALIGNMENT:        return "MOVE_WIN_ALIGNMENT";
        case MOVE_WIN_ALIGNMENT_CONFERM:return "MOVE_WIN_ALIGNMENT_CONFERM";
        case MOVE_WIN_CAPTURE:          return "MOVE_WIN_CAPTURE";
    }
    return "?";
}

// Black, White, Black, White... (Black starts). The lists may differ by one move.
Moves interleave(const Moves& black, const Moves& white) {
    Moves out;
    for (size_t i = 0; i < black.size() || i < white.size(); i++) {
        if (i < black.size()) out.push_back(black[i]);
        if (i < white.size()) out.push_back(white[i]);
    }
    return out;
}

// Plays every move with the real rules. Each of them must be a plain legal move.
bool build(Rules& rules, const Moves& moves, std::string& detail) {
    for (size_t i = 0; i < moves.size(); i++) {
        MoveResult r = rules.applyMove(moves[i].x, moves[i].y);
        if (r != MOVE_OK) {
            detail = "SETUP ERROR: move " + std::to_string(i + 1) + " (" +
                     std::to_string(moves[i].x) + "," + std::to_string(moves[i].y) +
                     ") returned " + resultName(r);
            return false;
        }
    }
    return true;
}

bool expectResult(MoveResult got, MoveResult want, std::string& detail) {
    if (got == want)
        return true;
    detail = std::string("expected ") + resultName(want) + ", got " + resultName(got);
    return false;
}

// Harmless stones, far from every test position.
const Pos F1 = {17, 1}, F2 = {1, 17}, F3 = {17, 17}, F4 = {1, 1}, F5 = {17, 9};

// Four rounds of "Black plays a pair, White flanks it and captures it": White gets 2 stones each.
Moves captureRounds(const std::vector<int>& rows) {
    Moves m;
    for (int r : rows) {
        m.push_back({6, r});   // Black
        m.push_back({5, r});   // White flank
        m.push_back({7, r});   // Black (pair complete)
        m.push_back({8, r});   // White captures the pair
    }
    return m;
}

// The "breakable five" position: Black has a horizontal five on row 5 (x = 3..7) and the stone
// (5,5) is part of a vertical pair (5,5)-(5,6) with a White stone at (5,7): White can break the
// five by playing (5,4). The last Black move (5,5) completes the five.
const Moves FIVE_BLACK = {{3,5}, {4,5}, {6,5}, {5,6}, {7,5}};

// ===========================================================================
// PART A: basic rules (these must pass)
// ===========================================================================

bool tCapturePair(std::string& d) {
    Rules r;
    if (!build(r, interleave({{6,5},{7,5}}, {{5,5},{8,5}}), d)) return false;
    if (r.getCell(6,5) != EMPTY || r.getCell(7,5) != EMPTY) { d = "the flanked pair is still on the board"; return false; }
    if (r.getCaptureStones(WHITE) != 2) { d = "White capture counter is not 2"; return false; }
    return true;
}

bool tNoCaptureOfThree(std::string& d) {
    Rules r;
    if (!build(r, interleave({{6,5},{7,5},{8,5}}, {{5,5},F1,{9,5}}), d)) return false;
    if (r.getCell(6,5) != BLACK || r.getCell(7,5) != BLACK || r.getCell(8,5) != BLACK) { d = "three stones in a row were captured"; return false; }
    if (r.getCaptureStones(WHITE) != 0) { d = "capture counter should stay 0"; return false; }
    return true;
}

bool tMoveIntoCapture(std::string& d) {
    Rules r;   // Black plays the second stone of a pair between two White stones: it is safe
    if (!build(r, interleave({{6,5},F1,{7,5}}, {{5,5},{8,5}}), d)) return false;
    if (r.getCell(6,5) != BLACK || r.getCell(7,5) != BLACK) { d = "a pair that moved between two enemy stones was captured"; return false; }
    if (r.getCaptureStones(WHITE) != 0) { d = "capture counter should stay 0"; return false; }
    return true;
}

bool tFiveWins(std::string& d) {
    Rules r;
    if (!build(r, interleave({{5,5},{6,5},{7,5},{8,5}}, {F1,F2,F3,F4}), d)) return false;
    return expectResult(r.applyMove(9,5), MOVE_WIN_ALIGNMENT, d);
}

bool tSixWins(std::string& d) {   // the subject: 5 or more is a win
    Rules r;
    if (!build(r, interleave({{3,5},{4,5},{6,5},{7,5},{8,5}}, {F1,F2,F3,F4,F5}), d)) return false;
    return expectResult(r.applyMove(5,5), MOVE_WIN_ALIGNMENT, d);
}

bool tTenCapturesWin(std::string& d) {
    Rules r;
    Moves m = captureRounds({3, 6, 9, 12, 15});
    Pos last = m.back();
    m.pop_back();
    if (!build(r, m, d)) return false;
    if (!expectResult(r.applyMove(last.x, last.y), MOVE_WIN_CAPTURE, d)) return false;
    if (r.getCaptureStones(WHITE) != 10) { d = "White should have 10 captured stones"; return false; }
    return true;
}

bool tRealDoubleThree(std::string& d) {
    Rules r;
    if (!build(r, interleave({{5,7},{6,7},{7,5},{7,6}}, {F1,F2,F3,F4}), d)) return false;
    return expectResult(r.applyMove(7,7), MOVE_DOUBLE_THREE, d);
}

bool tDoubleThreeBlocked(std::string& d) {   // appendix: one three is obstructed, so the move is legal
    Rules r;
    if (!build(r, interleave({{5,7},{6,7},{7,5},{7,6}}, {F1,F2,{7,4},F3}), d)) return false;
    return expectResult(r.applyMove(7,7), MOVE_OK, d);
}

bool tDoubleThreeByCapture(std::string& d) {   // appendix: a double-three made by capturing a pair is allowed
    Rules r;
    if (!build(r, interleave({{5,7},{6,7},{7,5},{7,6},{10,10}}, {{8,8},{9,9},F1,F2,F3}), d)) return false;
    if (!expectResult(r.applyMove(7,7), MOVE_OK, d)) return false;
    if (r.getCell(8,8) != EMPTY || r.getCell(9,9) != EMPTY) { d = "the pair was not captured"; return false; }
    return true;
}

bool tBreakableFiveNotBroken(std::string& d) {   // White does not break the five: Black wins
    Rules r;
    if (!build(r, interleave(FIVE_BLACK, {{5,7},F1,F2,F3,F4}), d)) return false;
    if (!expectResult(r.applyMove(5,5), MOVE_OK, d)) return false;       // not a win yet
    if (!r.hasPendingWin() || r.getPendingWinner() != BLACK) { d = "the breakable five was not remembered as pending"; return false; }
    return expectResult(r.applyMove(1,9), MOVE_WIN_ALIGNMENT_CONFERM, d);
}

bool tBreakableFiveBroken(std::string& d) {   // White breaks the five by capturing (5,5)-(5,6)
    Rules r;
    if (!build(r, interleave(FIVE_BLACK, {{5,7},F1,F2,F3,F4}), d)) return false;
    if (!expectResult(r.applyMove(5,5), MOVE_OK, d)) return false;
    if (!expectResult(r.applyMove(5,4), MOVE_OK, d)) return false;
    if (r.getCell(5,5) != EMPTY) { d = "the pair was not captured"; return false; }
    if (r.hasPendingWin()) { d = "the pending win should be gone after the five was broken"; return false; }
    return true;
}

// ===========================================================================
// PART B: suspected problems
// ===========================================================================

// A capture that does NOT touch the five must not cancel it.
bool tUnrelatedCapture(std::string& d) {
    Rules r;
    Moves black = FIVE_BLACK;
    black.push_back({12,12});
    black.push_back({13,12});
    Moves white = {{5,7}, {11,12}, F1, F2, F3, F4, F5};
    // order of the stones: 3,5 4,5 6,5 5,6 7,5 12,12 13,12 against 5,7 11,12 F1..F5
    if (!build(r, interleave(black, white), d)) return false;
    if (!expectResult(r.applyMove(5,5), MOVE_OK, d)) return false;       // Black makes the breakable five
    // White captures (12,12)-(13,12) with (14,12): this does not break the five.
    MoveResult got = r.applyMove(14,12);
    if (r.getCell(12,12) != EMPTY) { d = "SETUP ERROR: the unrelated pair was not captured"; return false; }
    if (got != MOVE_WIN_ALIGNMENT_CONFERM) {
        d = std::string("White captured a pair far from the five. The five is still there, so Black must win. Got ") +
            resultName(got) + " (the pending win was cancelled)";
        return false;
    }
    return true;
}

// The subject: if a player already lost 4 pairs and the opponent can capture one more,
// the opponent wins by capture, so a five does not win.
bool tFourPairsRule(std::string& d) {
    Rules r;
    Moves m = captureRounds({3, 6, 9, 12});                        // White already captured 8 stones
    Moves black = {{13,15}, {14,15}, {3,1}, {4,1}, {5,1}, {6,1}};
    Moves white = {{12,15}, {17,17}, {1,17}, {17,5}, {1,13}, {10,17}};
    Moves rest = interleave(black, white);
    m.insert(m.end(), rest.begin(), rest.end());
    if (!build(r, m, d)) return false;
    if (r.getCaptureStones(WHITE) != 8) { d = "SETUP ERROR: White should have 8 captured stones"; return false; }
    // Black completes an unbreakable five, but White can still capture (13,15)-(14,15) with (15,15) and reach 10.
    MoveResult got = r.applyMove(7,1);
    if (got == MOVE_WIN_ALIGNMENT || got == MOVE_WIN_ALIGNMENT_CONFERM) {
        d = std::string("Black has lost 4 pairs and White can capture one more, but the five already won (") +
            resultName(got) + ")";
        return false;
    }
    return expectResult(r.applyMove(15,15), MOVE_WIN_CAPTURE, d);
}

// B E X X X E B can never become an open four: it is not a free-three, so two of them are legal.
bool tPseudoFreeThree(std::string& d) {
    Rules r;
    if (!build(r, interleave({{6,7},{8,7},{7,6},{7,8}}, {{4,7},{10,7},{7,4},{7,10}}), d)) return false;
    MoveResult got = r.applyMove(7,7);
    if (got == MOVE_DOUBLE_THREE) {
        d = "(7,7) makes two lines like  W . B B B . W  (they cannot become an open four), but it was refused as a double-three";
        return false;
    }
    return expectResult(got, MOVE_OK, d);
}

// After a refused double-three the board must be exactly as before, including the last move.
bool tLastMoveRestored(std::string& d) {
    Rules r;
    if (!build(r, interleave({{5,7},{6,7},{7,5},{7,6}}, {F1,F2,F3,F4}), d)) return false;
    if (!expectResult(r.applyMove(7,7), MOVE_DOUBLE_THREE, d)) return false;
    if (r.getCell(7,7) != EMPTY) { d = "the refused stone is still on the board"; return false; }
    if (r.getplayer() != BLACK) { d = "after a refused move it must still be Black's turn"; return false; }
    std::pair<int, int> last = r.getLastMove();
    if (last.first != F4.x || last.second != F4.y) {
        d = "last move is (" + std::to_string(last.first) + "," + std::to_string(last.second) +
            ") but the last accepted move was (" + std::to_string(F4.x) + "," + std::to_string(F4.y) + ")";
        return false;
    }
    return true;
}

struct Test {
    const char* name;
    bool (*fn)(std::string&);
};

} // namespace

int main() {
    const std::vector<Test> sanity = {
        {"capture a pair",                              tCapturePair},
        {"three stones are not captured",               tNoCaptureOfThree},
        {"moving into a flanked spot is safe",          tMoveIntoCapture},
        {"five in a row wins",                          tFiveWins},
        {"six in a row wins (5 or more)",               tSixWins},
        {"10 captured stones win",                      tTenCapturesWin},
        {"double-three is refused",                     tRealDoubleThree},
        {"double-three with a blocked end is legal",    tDoubleThreeBlocked},
        {"double-three by capturing is legal",          tDoubleThreeByCapture},
        {"breakable five, not broken: Black wins",      tBreakableFiveNotBroken},
        {"breakable five, broken by capture: goes on",  tBreakableFiveBroken},
    };
    const std::vector<Test> suspected = {
        {"capture elsewhere keeps the pending five",    tUnrelatedCapture},
        {"4 lost pairs + one more capture possible",    tFourPairsRule},
        {"B . X X X . B is not a free-three",           tPseudoFreeThree},
        {"last move restored after refused move",       tLastMoveRestored},
    };

    int sanityFail = 0;
    int bugs = 0;
    std::string d;

    printf("PART A: basic rules (all must pass)\n");
    for (const auto& t : sanity) {
        d.clear();
        bool ok = t.fn(d);
        printf("  [%s] %s\n", ok ? "PASS" : "FAIL", t.name);
        if (!ok) {
            printf("         %s\n", d.c_str());
            sanityFail++;
        }
    }

    printf("\nPART B: suspected problems\n");
    for (const auto& t : suspected) {
        d.clear();
        bool ok = t.fn(d);
        printf("  [%s] %s\n", ok ? "OK           " : "BUG CONFIRMED", t.name);
        if (!ok) {
            printf("         %s\n", d.c_str());
            bugs++;
        }
    }

    printf("\nSUMMARY\n");
    printf("  basic rules failing  : %d / %d\n", sanityFail, (int)sanity.size());
    printf("  suspected bugs found : %d / %d\n", bugs, (int)suspected.size());
    return (sanityFail || bugs) ? 1 : 0;
}