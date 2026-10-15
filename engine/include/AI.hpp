#ifndef AI_HPP
# define AI_HPP
 
# include <iostream>
# include <utility>
# include <set>
#include "Rules.hpp"
#include <chrono>
 
struct Move {
    int x;
    int y;
    int score;
};
 
static const int INF = 1000000000;

class AI {
  private:
    Rules& rules;
    Cell aiColor;
    mutable std::chrono::steady_clock::time_point deadline;
    mutable bool timeUp = false;
    mutable unsigned int nodeCounter = 0;
  public:
    AI(Rules& r, Cell color) : rules(r), aiColor(color){};
    std::set<std::pair<int,int>> generateCandidates() const;
    void addNeighborhoodCandidates(int x, int y, std::set<std::pair<int,int>>& condidates) const;
    std::vector<Move> selectCandidates(Cell player, size_t nodeTopN) const;
    std::vector<Move> selectCandidatesFast(Cell player, size_t TopN) const;
    int getLineWeight(int length) const;
    int minimax(int depth, int alpha, int beta, bool isMaximizing) const;
    int Heuristic() const;
    std::pair<int, int> findBestAIMove();
};

#endif