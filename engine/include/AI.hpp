#ifndef AI_HPP
# define AI_HPP
 
# include <iostream>
# include <utility>
# include <set>
#include "Rules.hpp"
 
struct Move {
    int x;
    int y;
    int score;
};
 
class AI {
  private:
    Rules& rules;
    Cell aiColor;
  public:
    AI(Rules& r, Cell color) : rules(r), aiColor(color){};
    std::set<std::pair<int,int>> generateCandidates() const;
    void addNeighborhoodCandidates(int x, int y, std::set<std::pair<int,int>>& condidates) const;
    std::vector<Move> selectCandidates(Cell player, size_t nodeTopN) const;
    int getLineWeight(int length) const;
    int minimax(int depth, int alpha, int beta, bool isMaximizing) const;
    int Heuristic() const;
    const std::vector<std::pair<int, int>>& getPlacedStones() const;
    std::pair<int, int> findBestAIMove();
};

#endif