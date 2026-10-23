#include "../include/AI.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <vector>

static const int WIN_SCORE = 100000000;
static const int SEARCH_RADIUS = 1; // radius used inside the search (the root uses 2)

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
    int score = 0;
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    const std::vector<std::pair<int, int>> &placedStones = rules.getPlacedStones();
    Cell opponent = (aiColor == BLACK) ? WHITE : BLACK;
    for (const auto &element : placedStones)
    {
        Cell c = rules.getCell(element.first, element.second);
        if (c == EMPTY)
            continue;
        int stoneScore = 0;
        bool hasFive = false;
        int bestWeight = 0;
        int bestLength = 0;
        int count = 0;
        for (int i = 0; i < 4; i++)
        {
            int counter1 = rules.countDirection(element.first, element.second, directions[i].first, directions[i].second, c);
            int counter2 = rules.countDirection(element.first, element.second, -directions[i].first, -directions[i].second, c);
            int length = 1 + counter1 + counter2;
            int weight = rules.getFreedom(element.first, element.second, directions[i].first, directions[i].second, counter1, counter2, c, length);
            if (rules.hasSpaceForFive(element.first, element.second, directions[i].first, directions[i].second, c, length))
                hasFive = true;
            if (weight > bestWeight)
            {
                bestWeight = weight;
                bestLength = length;
            }
            if (weight >= 500)
                count++;
        }
        stoneScore = bestWeight;
        std::pair<int, int> lastCoor = rules.getLastMove();
        if (element.first == lastCoor.first && element.second == lastCoor.second && c == opponent)
            stoneScore += bestWeight / 2;
        if (rules.isVulnerableToCapture(element.first, element.second, c))
            stoneScore -= 100;
        if (hasFive && bestLength > 3)
            stoneScore += 15000;
        if (count >= 2)
            stoneScore += 15000;
        if (c == aiColor)
            score += stoneScore;
        else
            score -= stoneScore;
    }
    int myCaptures = rules.getCaptureStones(aiColor);
    int oppCaptures = rules.getCaptureStones(opponent);
    score += myCaptures * myCaptures * 1000;
    score -= oppCaptures * oppCaptures * 1000;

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
    const double timeLimit = 0.45;
    auto start = std::chrono::steady_clock::now();
    deadline = start + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                           std::chrono::duration<double>(timeLimit));
    timeUp = false;
    nodeCounter = 0;
    lastDepth = 0;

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
        return {-1, -1};

    // A move that wins right now needs no search.
    for (const auto &m : candidates)
    {
        MoveRecord res = rules.playMove(m.x, m.y);
        bool win = isWinningMove(rules, m.x, m.y, aiColor);
        rules.undoMove(res);
        if (win)
            return {m.x, m.y};
    }

    std::pair<int, int> bestMoveOverall = {candidates[0].x, candidates[0].y};
    int reachedDepth = 0;

    for (int depth = 1; depth <= 20; depth++)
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
    std::cout << "depth " << reachedDepth << ", nodes " << nodeCounter << std::endl;
    return bestMoveOverall;
}