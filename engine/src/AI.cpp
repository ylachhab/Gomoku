#include "../include/AI.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <vector>
#include <cstdlib>
#include <random>


static const int WIN_SCORE = 100000000;
static const int SEARCH_RADIUS = 1; // radius used inside the search (the root uses 2)

namespace {
struct Tally {
    int total = 0;        // sum of the weights of every line of this color
    int fours = 0;        // lines that need one more stone to make five
    int openFours = 0;    // fours with both ends free
    int openThrees = 0;   // threes that can become an open four
};
}

// A candidate cell with its alignments, computed once and shared.
struct CellInfo
{
    int x, y;
    int mine;   // longest line I would make here
    int theirs; // longest line the opponent would make here
};

static std::vector<CellInfo> buildInfo(const Rules &rules,
                                       const std::vector<std::pair<int, int>> &cells,
                                       Cell player)
{
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    std::vector<CellInfo> infos;
    infos.reserve(cells.size());
    for (const auto &c : cells)
        infos.push_back({c.first, c.second,
                         rules.getMaxAlignment(c.first, c.second, player),
                         rules.getMaxAlignment(c.first, c.second, opponent)});
    return infos;
}

// Extra ranking points for capture moves (mine) and for cells that stop an opponent capture.
static int captureBonus(const Rules &rules, int x, int y, Cell player)
{
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    int bonus = 0;

    int mine = rules.capturePairsAt(x, y, player);
    if (mine > 0)
    {
        bonus += mine * 3000;
        if (rules.getCaptureStones(player) + 2 * mine >= 10)
            bonus += 1000000; // this capture wins the game
    }
    int theirs = rules.capturePairsAt(x, y, opponent);
    if (theirs > 0)
    {
        bonus += theirs * 1500;
        if (rules.getCaptureStones(opponent) + 2 * theirs >= 10)
            bonus += 900000; // blocks the capture that would make them win
    }
    return bonus;
}

// Call it after the move was played: did this move win the game?
static bool isWinningMove(const Rules &rules, int x, int y, Cell player)
{
    return rules.getCaptureStones(player) >= 10 || rules.hasUnbreakableFive(x, y, player);
}

static std::vector<Move> rankCandidates(const AI &ai, const Rules &rules,
                                        const std::vector<CellInfo> &cells,
                                        Cell player, size_t topN)
{
    std::vector<Move> scored;
    scored.reserve(cells.size());

    for (const auto &c : cells)
    {
        int score = ai.getLineWeight(c.mine) + ai.getLineWeight(c.theirs) + captureBonus(rules, c.x, c.y, player);
        scored.push_back({c.x, c.y, score});
    }
    std::stable_sort(scored.begin(), scored.end(), [](const Move &a, const Move &b)
                     { return a.score > b.score; });
    // The double-three test is slow, so only the best cells get tested, until we have topN legal moves.
    std::vector<Move> result;
    for (const auto &m : scored)
    {
        if (result.size() >= topN)
            break;
        if (!rules.wouldCapture(m.x, m.y, player) &&
            rules.isDoubleThree(m.x, m.y, player))
            continue; // illegal double-three
        result.push_back(m);
    }
    return result;
}

// The opponent can complete a five on his next move. The only sensible moves are:
// complete my own five, block his cell, or capture.
static bool forcedMoves(const Rules &rules,
                        const std::vector<CellInfo> &cells,
                        Cell player, std::vector<Move> &out)
{
    bool threat = false;
    for (const auto &c : cells)
    {
        if (c.theirs >= 5)
        {
            threat = true;
            break;
        }
    }
    if (!threat)
        return false; // no threat: normal ranking

    bool added[19][19] = {};
    auto add = [&](int x, int y)
    {
        if (added[x][y])
            return;
        if (!rules.wouldCapture(x, y, player) && rules.isDoubleThree(x, y, player))
            return; // illegal double-three
        added[x][y] = true;
        out.push_back({x, y, 0});
    };

    for (const auto &c : cells) // 1. my own five
        if (c.mine >= 5)
            add(c.x, c.y);
    for (const auto &c : cells) // 2. block his cell
        if (c.theirs >= 5)
            add(c.x, c.y);
    for (const auto &c : cells) // 3. captures
        if (rules.capturePairsAt(c.x, c.y, player) > 0)
            add(c.x, c.y);

    return !out.empty();
}

void AI::setTimeLimit(double timer){
    timeLimit = timer;
}

void AI::setColor(Cell color){
    aiColor = color;
}

std::vector<std::pair<int, int>> AI::generateCandidates(int radius) const
{
    std::vector<std::pair<int, int>> candidates;
    candidates.reserve(128);
    bool seen[19][19] = {};

    for (const auto &s : rules.getPlacedStones())
    {
        for (int dy = -radius; dy <= radius; dy++)
        {
            for (int dx = -radius; dx <= radius; dx++)
            {
                int nx = s.first + dx;
                int ny = s.second + dy;
                if (rules.isInside(nx, ny) && rules.isEmpty(nx, ny) && !seen[nx][ny])
                {
                    seen[nx][ny] = true;
                    candidates.push_back({nx, ny});
                }
            }
        }
    }
    return candidates;
}

int AI::getLineWeight(int length) const
{
    if (length >= 5)
        return 1000000;
    if (length == 4)
        return 10000;
    if (length == 3)
        return 500;
    if (length == 2)
        return 50;
    return 1;
}

std::vector<Move> AI::selectCandidates(Cell player, size_t TopN) const
{
    return rankCandidates(*this, rules,
                          buildInfo(rules, generateCandidates(2), player), player, TopN);
}

std::vector<Move> AI::selectCandidatesFast(Cell player, size_t TopN) const
{
    return rankCandidates(*this, rules,
                          buildInfo(rules, generateCandidates(SEARCH_RADIUS), player), player, TopN);
}

int AI::Heuristic() const
{
    static const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    const Cell opponent = (aiColor == BLACK) ? WHITE : BLACK;
    Tally tally[3];                                   // indexed by Cell

    auto freeAt = [&](int x, int y) { return rules.isInside(x, y) && rules.isEmpty(x, y); };

    for (const auto &s : rules.getPlacedStones())
    {
        const Cell c = rules.getCell(s.first, s.second);
        if (c == EMPTY)
            continue;
        Tally &t = tally[c];

        if (rules.isVulnerableToCapture(s.first, s.second, c))
            t.total -= 100;

        for (int i = 0; i < 4; i++)
        {
            const int dx = dirs[i][0], dy = dirs[i][1];

            // 1. each line is scored once: only from its first stone
            if (rules.getCell(s.first - dx, s.second - dy) == c)
                continue;

            const int len = 1 + rules.countDirection(s.first, s.second, dx, dy, c);
            const int fx = s.first + dx * len, fy = s.second + dy * len;   // cell after the line
            const int bx = s.first - dx, by = s.second - dy;               // cell before the line
            const bool gapThenStone = freeAt(fx, fy) && rules.getCell(fx + dx, fy + dy) == c;

            if (len == 1 && !gapThenStone)
                continue;
            if (!rules.hasSpaceForFive(s.first, s.second, dx, dy, c, len))
                continue;                                                  // dead line

            if (len >= 2)
            {
                int w = rules.getFreedom(s.first, s.second, dx, dy, len - 1, 0, c, len);
                // _ X X X _ with no room for an open four is not a real open three
                if (len == 3 && w == 500 && !freeAt(fx + dx, fy + dy) && !freeAt(bx - dx, by - dy))
                    w = 100;
                t.total += w;
                if (w == 5000)
                    t.openFours++;
                else if (w == 1000)
                    t.fours++;
                else if (w == 500)
                    t.openThrees++;
            }

            // 2. split lines: X X _ X, X _ X X, X X _ X X
            if (len <= 3 && gapThenStone)
            {
                const int sx = fx + dx, sy = fy + dy;                      // first stone after the gap
                const int len2 = 1 + rules.countDirection(sx, sy, dx, dy, c);
                const int n = len + len2;
                if (n == 3 || n == 4)
                {
                    const bool openA = freeAt(bx, by);
                    const bool openB = freeAt(sx + dx * len2, sy + dy * len2);
                    if (n == 4)                                            // one stone in the gap makes five
                    {
                        t.total += 900;
                        t.fours++;
                    }
                    else if (openA && openB)                               // the gap makes an open four
                    {
                        t.total += 400;
                        t.openThrees++;
                    }
                    else if (openA || openB)
                        t.total += 80;
                }
            }
        }
    }

    // 3. figures: combinations, counted once per color
    const Cell colors[2] = {BLACK, WHITE};
    for (Cell c : colors)
    {
        Tally &t = tally[c];
        const int fours = t.fours + t.openFours;
        if (fours >= 2 || (fours >= 1 && t.openThrees >= 1) || t.openThrees >= 2)
            t.total += 15000;
    }

    // 4. side to move
    const Cell mover = rules.getplayer();
    Tally &tMove = tally[mover];
    Tally &tOther = tally[(mover == BLACK) ? WHITE : BLACK];
    if (tMove.fours + tMove.openFours > 0)
        tMove.total += 60000;          // the side to move completes a five now
    else if (tOther.openFours > 0)
        tOther.total += 60000;         // an open four cannot be stopped with one move
    else if (tOther.fours > 0)
        tOther.total += 3000;          // the side to move is forced to block
    else if (tMove.openThrees > 0)
        tMove.total += 5000;           // it becomes an open four on this move

    int score = tally[aiColor].total - tally[opponent].total;

    const int myCaptures = rules.getCaptureStones(aiColor);
    const int oppCaptures = rules.getCaptureStones(opponent);
    score += myCaptures * myCaptures * 300;
    score -= oppCaptures * oppCaptures * 300;

    // 5. dynamic part: lines the opponent has been building with his recent moves
    const size_t h = oppHistory.size();
    for (size_t i = 0; i + 1 < h; i++)
    {
        for (size_t j = i + 1; j < h; j++)
        {
            const int ddx = oppHistory[j].first - oppHistory[i].first;
            const int ddy = oppHistory[j].second - oppHistory[i].second;
            const int dist = std::max(std::abs(ddx), std::abs(ddy));
            if (dist < 2 || dist > 4)
                continue;
            if (ddx != 0 && ddy != 0 && std::abs(ddx) != std::abs(ddy))
                continue;                                  // not on one line
            if (rules.getCell(oppHistory[i].first, oppHistory[i].second) != opponent ||
                rules.getCell(oppHistory[j].first, oppHistory[j].second) != opponent)
                continue;                                  // one of them was captured

            const int sx = (ddx > 0) - (ddx < 0), sy = (ddy > 0) - (ddy < 0);
            bool clear = true;
            for (int k = 1; k < dist && clear; k++)        // every cell between must be empty
                clear = (rules.getCell(oppHistory[i].first + sx * k,
                                       oppHistory[i].second + sy * k) == EMPTY);
            if (!clear)
                continue;

            int bonus = (dist == 2) ? 60 : (dist == 3) ? 40 : 25;
            if (j == h - 1)
                bonus *= 2;                                // it involves his last move
            score -= bonus;
        }
    }
    return score;
}

int AI::minimax(int depth, int alpha, int beta, bool isMaximizing) const
{
    if (timeUp)
        return 0;
    if ((++nodeCounter & 63) == 0 &&
        std::chrono::steady_clock::now() >= deadline)
    {
        timeUp = true;
        return 0;
    }
    if (depth == 0)
        return Heuristic();

    // distance from the root: killer moves are stored per ply
    int ply = iterDepth - depth;
    if (ply < 0)
        ply = 0;
    if (ply >= MAX_PLY)
        ply = MAX_PLY - 1;

    // ---- 1. table lookup ----
    const int alphaOrig = alpha;
    const int betaOrig = beta;
    const uint64_t key = rules.getHash();
    int ttX = -1, ttY = -1;
    {
        const TTEntry &e = table[key & TT_MASK];
        if (e.key == key)
        {
            ttX = e.bestX;
            ttY = e.bestY;
            if (e.depth >= depth)
            {
                if (e.flag == TT_EXACT)
                    return e.score;
                if (e.flag == TT_LOWER)
                    alpha = std::max(alpha, e.score);
                else
                    beta = std::min(beta, e.score);
                if (alpha >= beta)
                    return e.score;
            }
        }
    }

    // ---- 2. build the move list ----
    Cell player = isMaximizing ? aiColor : (aiColor == BLACK ? WHITE : BLACK);
    size_t nodeTopN;
    if (depth <= 2)
        nodeTopN = 4;
    else if (depth <= 5)
        nodeTopN = 6;
    else
        nodeTopN = 10;
    if (rules.getPlacedStones().size() < 8) // opening: search narrower
        nodeTopN = std::min(nodeTopN, (size_t)6);

    std::vector<CellInfo> cells = buildInfo(rules, generateCandidates(SEARCH_RADIUS), player);
    std::vector<Move> candidates;
    if (!forcedMoves(rules, cells, player, candidates))
        candidates = rankCandidates(*this, rules, cells, player, nodeTopN);
    if (candidates.empty())
        return Heuristic();

    // ---- 3. move ordering: table move, then the 2 killers, then the static order ----
    auto promote = [&](int x, int y)
    {
        if (x < 0)
            return;
        for (size_t i = 0; i < candidates.size(); i++)
        {
            if (candidates[i].x == x && candidates[i].y == y)
            {
                std::rotate(candidates.begin(), candidates.begin() + i,
                            candidates.begin() + i + 1);
                return;
            }
        }
    };
    promote(killers[ply][1][0], killers[ply][1][1]);
    promote(killers[ply][0][0], killers[ply][0][1]);
    promote(ttX, ttY);

    // ---- 4. search (principal variation search) ----
    int value = isMaximizing ? -INF : INF;
    int bestX = -1, bestY = -1;
    bool firstMove = true;
    for (const auto &element : candidates)
    {
        MoveRecord res = rules.playMove(element.x, element.y);
        int score;
        if (isWinningMove(rules, element.x, element.y, player))
        {
            score = isMaximizing ? (WIN_SCORE + depth) : -(WIN_SCORE + depth); // faster win = better
        }
        else if (firstMove)
        {
            score = minimax(depth - 1, alpha, beta, !isMaximizing); // full window
        }
        else if (isMaximizing)
        {
            score = minimax(depth - 1, alpha, alpha + 1, false); // null window
            if (!timeUp && score > alpha && score < beta)
                score = minimax(depth - 1, alpha, beta, false); // better than expected: re-search
        }
        else
        {
            score = minimax(depth - 1, beta - 1, beta, true); // null window
            if (!timeUp && score < beta && score > alpha)
                score = minimax(depth - 1, alpha, beta, true); // better than expected: re-search
        }
        firstMove = false;
        rules.undoMove(res);

        if (timeUp)
            return 0;
        if (isMaximizing)
        {
            if (score > value)
            {
                value = score;
                bestX = element.x;
                bestY = element.y;
            }
            alpha = std::max(alpha, value);
        }
        else
        {
            if (score < value)
            {
                value = score;
                bestX = element.x;
                bestY = element.y;
            }
            beta = std::min(beta, value);
        }
        if (alpha >= beta)
        {
            // this move caused a cutoff: remember it as a killer for this ply
            if (killers[ply][0][0] != element.x || killers[ply][0][1] != element.y)
            {
                killers[ply][1][0] = killers[ply][0][0];
                killers[ply][1][1] = killers[ply][0][1];
                killers[ply][0][0] = element.x;
                killers[ply][0][1] = element.y;
            }
            break;
        }
    }

    // ---- 5. store the result ----
    TTEntry &slot = table[key & TT_MASK];
    if (slot.key != key || depth >= slot.depth)
    {
        slot.key = key;
        slot.score = value;
        slot.depth = depth;
        slot.bestX = bestX;
        slot.bestY = bestY;
        if (value <= alphaOrig)
            slot.flag = TT_UPPER;
        else if (value >= betaOrig)
            slot.flag = TT_LOWER;
        else
            slot.flag = TT_EXACT;
    }
    return value;
}

std::pair<int, int> AI::findBestAIMove()
{
    // const double timeLimit = 0.45;
    auto start = std::chrono::steady_clock::now();
    deadline = start + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                           std::chrono::duration<double>(timeLimit));
    timeUp = false;
    nodeCounter = 0;
    lastDepth = 0;

        // remember the opponent's last move (used by the dynamic part of the heuristic)
    if (rules.getPlacedStones().size() <= 1)
        oppHistory.clear();
    std::pair<int,int> lm = rules.getLastMove();
    if (lm.first >= 0 && (oppHistory.empty() || oppHistory.back() != lm))
    {
        oppHistory.push_back(lm);
        if (oppHistory.size() > 6)
            oppHistory.erase(oppHistory.begin());
    }
    rules.recomputeHash();
    for (int p = 0; p < MAX_PLY; p++)
        for (int k = 0; k < 2; k++)
            killers[p][k][0] = killers[p][k][1] = -1;
    Cell opponent = (aiColor == BLACK) ? WHITE : BLACK;
    std::vector<Move> candidates;

    // The opponent has a pending five: keep only the captures that really break it
    // (or that win by capture). A capture somewhere else would not help.
    if (rules.hasPendingWin() && rules.getPendingWinner() == opponent)
    {
        for (const auto &c : generateCandidates(2))
        {
            if (rules.capturePairsAt(c.first, c.second, aiColor) == 0)
                continue;
            MoveRecord res = rules.playMove(c.first, c.second);
            bool broken = !rules.hasFiveOnBoard(opponent);
            bool win = rules.getCaptureStones(aiColor) >= 10;
            rules.undoMove(res);
            if (broken || win)
                candidates.push_back({c.first, c.second, 0});
        }
    }
    if (candidates.empty())
    {
        std::vector<CellInfo> cells = buildInfo(rules, generateCandidates(2), aiColor);
        if (!forcedMoves(rules, cells, aiColor, candidates))
            candidates = rankCandidates(*this, rules, cells, aiColor, 10);
    }
    if (candidates.empty())
        return {9, 9};

    // A move that wins right now needs no search.
    for (const auto &m : candidates)
    {
        MoveRecord res = rules.playMove(m.x, m.y);
        bool win = isWinningMove(rules, m.x, m.y, aiColor);
        rules.undoMove(res);
        if (win)
            return {m.x, m.y};
    }

    if (easyMode)
    {
        std::mt19937 rng(
            std::chrono::steady_clock::now().time_since_epoch().count() ^
            (static_cast<uint32_t>(rules.getPlacedStones().size()) * 131071u));
        const size_t limit = std::min<size_t>(5, candidates.size());
        std::vector<Move> easyPool(candidates.begin(), candidates.begin() + limit);
        std::shuffle(easyPool.begin(), easyPool.end(), rng);
        return {easyPool[0].x, easyPool[0].y};
    }

    std::pair<int, int> bestMoveOverall = {candidates[0].x, candidates[0].y};
    int reachedDepth = 0;

    for (int depth = 1; depth <= maxDepth; depth++)
    {
        iterDepth = depth;
        int bestScore = -INF;
        size_t bestIndex = 0;
        int alpha = -INF, beta = INF;

        for (size_t i = 0; i < candidates.size(); i++)
        {
            MoveRecord res = rules.playMove(candidates[i].x, candidates[i].y);
            int score = minimax(depth - 1, alpha, beta, false);
            rules.undoMove(res);

            if (timeUp)
                break;
            if (score > bestScore)
            {
                bestScore = score;
                bestIndex = i;
            }
            if (score > alpha)
                alpha = score;
        }

        if (timeUp)
            break; // unfinished depth: keep the last complete result
        bestMoveOverall = {candidates[bestIndex].x, candidates[bestIndex].y};
        reachedDepth = depth;
        // best move first at the next depth: alpha-beta cuts more
        std::rotate(candidates.begin(), candidates.begin() + bestIndex,
                    candidates.begin() + bestIndex + 1);
    }

    lastDepth = reachedDepth;
    std::cerr << "depth " << reachedDepth << ", nodes " << nodeCounter << std::endl;
    return bestMoveOverall;
}


bool AI::setDifficulty(const std::string& level)
{
    if (level == "easy")
    {
        timeLimit = 0.05;
        maxDepth = 2;
        easyMode = true;
    }
    else if (level == "medium")
    {
        timeLimit = 0.20;
        maxDepth = 5;
        easyMode = false;
    }
    else if (level == "hard")
    {
        timeLimit = 0.45;
        maxDepth = 20;
        easyMode = false;
    }
    else
        return false;
    return true;
}

void AI::resetSearch()
{
    std::fill(table.begin(), table.end(), TTEntry());   // scores from the old game are wrong now
    lastDepth = 0;
    nodeCounter = 0;
    timeUp = false;
}