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

enum TTFlag { TT_EXACT, TT_LOWER, TT_UPPER };

struct TTEntry {
    uint64_t key = 0;
    int score = 0;
    int depth = -1;
    int flag = TT_EXACT;
    int bestX = -1;
    int bestY = -1;
};

static const size_t TT_SIZE = 1 << 20;            // about 1 million entries (about 24 MB)
static const size_t TT_MASK = TT_SIZE - 1;
static const int MAX_PLY = 64;
class AI {
  private:
    Rules& rules;
    Cell aiColor;
    mutable std::chrono::steady_clock::time_point deadline;
    mutable bool timeUp = false;
    mutable unsigned int nodeCounter = 0;
    mutable std::vector<TTEntry> table;
    int lastDepth = 0;   
      mutable int iterDepth = 0;                    // depth of the current deepening pass
    mutable int killers[MAX_PLY][2][2] = {};      // [ply][slot][x,y]
    std::vector<std::pair<int,int>> oppHistory;   // the opponent's last moves
    double timeLimit = 0.45;
    int maxDepth = 20;
    bool easyMode = false;
  public:
    AI(Rules& r, Cell color) : rules(r), aiColor(color), table(TT_SIZE) {};
    std::vector<std::pair<int,int>> generateCandidates(int radius) const;
    int getLineWeight(int length) const;
    std::vector<Move> selectCandidates(Cell player, size_t TopN) const;
    std::vector<Move> selectCandidatesFast(Cell player, size_t TopN) const;
    int Heuristic() const;
    int minimax(int depth, int alpha, int beta, bool isMaximizing) const;
    std::pair<int, int> findBestAIMove();
    int getLastDepth() const { return lastDepth; }
    void setTimeLimit(double timer);
    bool setDifficulty(const std::string& level);
    void resetSearch();
    void setColor(Cell color);
};

#endif