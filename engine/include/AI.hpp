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
  public:
    AI(Rules& r) : rules(r){};
    std::set<std::pair<int,int>> generateCandidates() const;
    void addNeighborhoodCandidates(int x, int y, std::set<std::pair<int,int>>& condidates) const;
    std::vector<Move> selectCandidates(Cell player) const;
    int getLineWeight(int length) const;
};
#endif