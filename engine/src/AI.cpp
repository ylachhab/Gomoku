#include "../include/AI.hpp"
#include <algorithm>
#include <chrono>

 
std::vector<std::pair<int,int>> AI::generateCandidates() const {
    std::vector<std::pair<int,int>> candidates;
    candidates.reserve(128);
    bool seen[19][19] = {};

    for (const auto& s : rules.getPlacedStones()) {
        for (int dy = -2; dy <= 2; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                int nx = s.first + dx;
                int ny = s.second + dy;
                if (rules.isInside(nx, ny) && rules.isEmpty(nx, ny) && !seen[nx][ny]) {
                    seen[nx][ny] = true;
                    candidates.push_back({nx, ny});
                }
            }
        }
    }
    return candidates;
}


int AI::getLineWeight(int length) const {
    if (length >= 5) return 1000000;
    if (length == 4) return 10000;
    if (length == 3) return 500;
    if (length == 2) return 50;
    return 1;
}

std::vector<Move> AI::selectCandidatesFast(Cell player, size_t TopN) const {
    std::vector<std::pair<int,int>> candidates = generateCandidates();
    std::vector<Move> scoredList;
    Cell opponent = (player == BLACK) ? WHITE : BLACK;

    for (const auto& element : candidates) {
        int line = rules.getMaxAlignment(element.first, element.second, player);
        int oppLine = rules.getMaxAlignment(element.first, element.second, opponent);
        int score = getLineWeight(line) + getLineWeight(oppLine);
        scoredList.push_back({element.first, element.second, score});
    }
    std::stable_sort(scoredList.begin(), scoredList.end(), [](const Move& a, const Move& b) {
        return a.score > b.score;
    });

    std::vector<Move> result;
    for (const auto& m : scoredList) {
        if (result.size() >= TopN)
            break;
        if (!rules.wouldCapture(m.x, m.y, player) &&
            rules.isDoubleThree(m.x, m.y, player))
            continue;
        result.push_back(m);
    }
    return result;
}
 
int AI::Heuristic() const {
    int score = 0;
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    const std::vector<std::pair<int, int>>& placedStones = rules.getPlacedStones();
    Cell opponent = (aiColor == BLACK) ? WHITE : BLACK;
    for (const auto& element : placedStones){
        Cell c = rules.getCell(element.first, element.second);
        if (c == EMPTY)
            continue;
        int stoneScore = 0;
        bool hasFive = false;
        int bestWeight = 0;
        int bestLength = 0;
        int count = 0;
        for (int i = 0; i < 4; i++){
            int counter1 = rules.countDirection(element.first, element.second, directions[i].first, directions[i].second, c);
            int counter2 = rules.countDirection(element.first, element.second, -directions[i].first, -directions[i].second, c);
            int length = 1 + counter1 + counter2;
            int weight = rules.getFreedom(element.first, element.second, directions[i].first, directions[i].second, counter1, counter2, c, length);
            if(rules.hasSpaceForFive(element.first, element.second, directions[i].first, directions[i].second, c, length))
                hasFive = true;
            if (weight > bestWeight){
                bestWeight = weight;
                bestLength = length;
            }
            if(weight >= 500)
                count++;
        }
        stoneScore = bestWeight;
        std::pair<int, int> lastCoor = rules.getLastMove(); 
        if(element.first == lastCoor.first && element.second == lastCoor.second && c == opponent)
            stoneScore += bestWeight / 2;
        if(rules.isVulnerableToCapture(element.first, element.second, c))
            stoneScore -= 100;
        if (hasFive && bestLength > 3)
            stoneScore += 15000;
        if(count >= 2)
            stoneScore +=15000;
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
 


int AI::minimax(int depth, int alpha, int beta, bool isMaximizing) const {
    if (timeUp)
        return 0;
    if ((++nodeCounter & 63) == 0 &&
        std::chrono::steady_clock::now() >= deadline) {
        timeUp = true;
        return 0;
    }
    if (depth == 0)
        return Heuristic();
    Cell player = isMaximizing ? aiColor : (aiColor == BLACK ? WHITE : BLACK);
    size_t nodeTopN;
    if (depth <= 2)      nodeTopN = 4;
    else if (depth <= 5) nodeTopN = 6;
    else                 nodeTopN = 10;
    std::vector<Move> candidates = selectCandidatesFast(player, nodeTopN);
    int value = isMaximizing ? -INF : INF;
    for (const auto& element : candidates) {
        MoveRecord res = rules.playMove(element.x, element.y);
        int score = minimax(depth - 1, alpha, beta, !isMaximizing);
        rules.undoMove(res);
        if (timeUp)
            return 0;
        if (isMaximizing) {
            value = (score > value) ? score : value;
            alpha = std::max(value, alpha);
        } else {
            value = (score < value) ? score : value;
            beta = std::min(value, beta);
        }
        if (alpha >= beta)
            break;
    }
    return value;
}

std::pair<int, int> AI::findBestAIMove() {
    const double timeLimit = 0.45;
    auto start = std::chrono::steady_clock::now();
    deadline = start + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                           std::chrono::duration<double>(timeLimit));
    timeUp = false;
    nodeCounter = 0;

    auto candidates = selectCandidatesFast(aiColor, 10);
    // if (candidates.empty())
    //     return {-1, -1};
    if (candidates.empty())
        return {9, 9};   // empty board: open in the center

    int reachedDepth = 0;
    std::pair<int, int> bestMoveOverall = {candidates[0].x, candidates[0].y};

    for (int depth = 1; depth <= 10; depth++) {
        int bestScore = -INF;
        std::pair<int, int> bestMoveThisDepth = {candidates[0].x, candidates[0].y};
        int alpha = -INF, beta = INF;

        for (const auto &m : candidates) {
            MoveRecord res = rules.playMove(m.x, m.y);
            int score = minimax(depth - 1, alpha, beta, false);
            rules.undoMove(res);

            if (timeUp)
                break;
            if (score > bestScore) {
                bestScore = score;
                bestMoveThisDepth = {m.x, m.y};
            }
            if (score > alpha)
                alpha = score;
        }

        if (timeUp)
            break;
        bestMoveOverall = bestMoveThisDepth;
        reachedDepth = depth;

        std::cerr << "depth " << reachedDepth << ", nodes " << nodeCounter << std::endl;
        // std::cout << "depth " << reachedDepth << ", nodes " << nodeCounter << std::endl;

    }

    return bestMoveOverall;
}