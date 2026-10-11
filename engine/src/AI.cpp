#include "../include/AI.hpp"
#include <algorithm>

std::set<std::pair<int,int>> AI::generateCandidates() const{
    std::set<std::pair<int, int>> condidates;
    int size = rules.getBoardSize();
    for (int j = 0; j < size; j++){
        for (int i = 0; i < size; i++){
            if(!rules.isEmpty(i, j))
                addNeighborhoodCandidates(i, j, condidates);
        }   
    }
    return condidates;
}

void AI::addNeighborhoodCandidates(int x, int y,std::set<std::pair<int,int>>& condidates) const{
    for (int dy = -2; dy <= 2; dy++){
        for (int dx = -2; dx <= 2; dx++){
            int newX = x + dx;
            int newY = y + dy;
            if (rules.isInside(newX, newY) && rules.isEmpty(newX, newY))
                condidates.insert({newX, newY});
        }   
    }
}

int AI::getLineWeight(int length) const {
    if (length >= 5) return 100000;
    if (length == 4) return 1000;
    if (length == 3) return 100;
    if (length == 2) return 10;
    return 1;
}

std::vector<Move> AI::selectCandidates(Cell player, size_t TopN) const{
    std::set<std::pair<int, int>> candidates = generateCandidates();
    std::vector<Move> scoredList;
	Cell opponent = (player == BLACK) ? WHITE : BLACK;
    for (const auto& element : candidates){
        // rules.placeStone(element.first, element.second);
        // bool bad = rules.isDoubleThree(element.first, element.second, player);
        // rules.undoStone(element.first, element.second);
        // if (bad) continue;
        if (rules.isDoubleThree(element.first, element.second, player)) {
            continue;
        }
        int line = rules.getMaxAlignment(element.first, element.second, player);
        int oppLine = rules.getMaxAlignment(element.first, element.second, opponent);
        int score = getLineWeight(line) + getLineWeight(oppLine);
        scoredList.push_back({element.first, element.second, score});
    }
    std::sort(scoredList.begin(), scoredList.end(), [](const Move& a, const Move& b) {
        return a.score > b.score;
    });
    if (scoredList.size() > TopN) {
        scoredList.resize(TopN);
    }
    return scoredList;
}


int AI::Heuristic() const {
    int score = 0;
    int size = rules.getBoardSize();
    // Cell opponent = (aiColor == BLACK) ? WHITE : BLACK;

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            Cell c = rules.getCell(x, y);
            if (c == EMPTY) continue;

            int len = rules.getMaxAlignment(x, y, c);
            int weight = getLineWeight(len);

            if (c == aiColor)
                score += weight;
            else
                score -= weight;
        }
    }
    return score;
}

int AI::minimax(int depth, int alpha, int beta, bool isMaximizing) const{
    if (depth == 0)
        return Heuristic();
    Cell player = isMaximizing ? aiColor : (aiColor == BLACK ? WHITE : BLACK); 
    size_t nodeTopN = (depth >= 3) ? 10 : 5; 
    std::vector<Move> candidates = selectCandidates(player, nodeTopN);
    // std::vector<Move> candidates = selectCandidates(player);
    int value = isMaximizing ? -1000000 : 1000000;
    for (const auto& element : candidates){
        rules.placeStone(element.x, element.y);
        int score = minimax(depth - 1, alpha, beta, !isMaximizing);
        rules.undoStone(element.x, element.y);
        if (isMaximizing)
        {
            value = (score > value) ? score : value;
            alpha = std::max(value, alpha);
        }
        else
        {
            value = (score < value) ? score : value;
            beta = std::min(value, beta);
        }
        if(alpha >= beta)
            break;
    }
    return value;
}