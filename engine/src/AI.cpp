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

std::vector<Move> AI::selectCandidates(Cell player) const{
    std::set<std::pair<int, int>> candidates = generateCandidates();
    std::vector<Move> scoredList;
	Cell opponent = (player == BLACK) ? WHITE : BLACK;
    for (const auto& element : candidates){
        rules.placeStone(element.first, element.second);
        bool bad = rules.isDoubleThree(element.first, element.second, player);
        rules.undoStone(element.first, element.second);
        if (bad) continue;
        int line = rules.getMaxAlignment(element.first, element.second, player);
        int oppLine = rules.getMaxAlignment(element.first, element.second, opponent);
        int score = getLineWeight(line) + getLineWeight(oppLine);
        scoredList.push_back({element.first, element.second, score});
    }
    std::sort(scoredList.begin(), scoredList.end(), [](const Move& a, const Move& b) {
        return a.score > b.score;
    });
    const size_t TOP_N = 20;
    if (scoredList.size() > TOP_N) {
        scoredList.resize(TOP_N);
    }
    return scoredList;
}

