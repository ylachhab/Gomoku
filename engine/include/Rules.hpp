#ifndef RULES_HPP
# define RULES_HPP
 
# include <iostream>
# include <utility>
#include <vector>
#include <cstdint>
 
enum Cell {EMPTY = 0, WHITE = 1, BLACK = 2};

enum MoveResult {
    MOVE_OK,
    MOVE_OCCUPIED,
    MOVE_DOUBLE_THREE,
    MOVE_WIN_ALIGNMENT,
    MOVE_WIN_ALIGNMENT_CONFERM,
    MOVE_WIN_CAPTURE,
    MOVE_DENIED,
    GAME_OVER
};

struct MoveRecord {
  int x;
  int y;
  std::vector<std::pair<int, int>> captured;
  bool prevPendingWin;
  Cell prevPendingWinner;
  int prevLastX;
  int prevLastY;
  uint64_t prevHash;  
};

class Rules {
  private:
    static const int size = 19;
    Cell grid[size][size];
    Cell currentPlayer;
    int capturedStonesP1;
    int capturedStonesP2;
    int lastX, lastY;
    bool pendingWin;
    Cell pendingWinner;
    std::vector<std::pair<int, int>> placedStones;
    std::vector<std::pair<int, int>> lastCaptured;
    uint64_t hash;
  public:  
    Rules();
    ~Rules();
    int getBoardSize() const;
    Cell getCell(int x, int y) const;
    int getCaptureStones(Cell player) const;
    bool isInside(int x, int y) const;
    bool isEmpty(int x, int y) const;
    Cell getPendingWinner() const;
    std::pair<int, int> getLastMove() const;
    bool placeStone(int x, int y);
    void undoStone(int x, int y);
    int countDirection(int x, int y, int dx, int dy, Cell player) const;
    bool wouldCapture(int x, int y, Cell player) const;
    void capture(int x, int y, int dx, int dy, Cell player,
            std::vector<std::pair<int, int>>* captured = nullptr);
    bool checkCapture(int x, int y, Cell player,
            std::vector<std::pair<int, int>>* captured = nullptr);
    bool checkWin(int x, int y, Cell player) ;
    void printBoard() const;
    Cell getplayer() const;
    std::vector<std::pair<int, int>> collectWinningLine(int x, int y, int dx, int dy, Cell player, int limit) const;
    bool isVulnerableToCapture(int x, int y, Cell player) const;
    bool checkVulnerableDirection(int x, int y, int dx, int dy, Cell player) const;
    void buildStrip(int x, int y, int dx, int dy, Cell player, char strip[9]) const;
    bool stripHasFreeThree(const char strip[9]) const;
    int capturePairsAt(int x, int y, Cell player) const;
    bool hasUnbreakableFive(int x, int y, Cell player) const;
    bool hasPendingWin() const;
    bool isDoubleThree(int x, int y, Cell player) const;
    int getMaxAlignment(int x, int y, Cell player) const;
    int getFreedom(int x, int y, int dx, int dy, int forwardCount, int backwardCount, Cell player, int length) const;
    const std::vector<std::pair<int, int>>& getPlacedStones() const;
    const std::vector<std::pair<int, int>>& getLastCaptured() const;
    bool hasSpaceForFive(int x, int y, int dx, int dy, Cell player, int length) const;
    MoveResult applyMove(int x, int y);
    MoveRecord playMove(int x, int y);
    void undoMove(const MoveRecord& rec);
    bool hasFiveOnBoard(Cell player) const;
    uint64_t getHash() const;
    void recomputeHash();
    bool hasVulnerablePair(Cell player) const;
    void reset();
};
 
#endif