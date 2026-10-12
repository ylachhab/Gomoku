#ifndef RULES_HPP
# define RULES_HPP

# include <iostream>
# include <utility>
#include <vector>

enum Cell {EMPTY = 0, WHITE = 1, BLACK = 2};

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
  public:  
    Rules();
    ~Rules();
    int getBoardSize() const;
    Cell getCell(int x, int y) const;
    int getCaptureStones(Cell player) const;
    bool isInside(int x, int y) const;
    bool isEmpty(int x, int y) const;
    std::pair<int, int> getLastMove() const;
    bool placeStone(int x, int y);
    void undoStone(int x, int y);
    int countDirection(int x, int y, int dx, int dy, Cell player) const;
    void capture(int x, int y, int dx, int dy, Cell player);
    bool checkWin(int x, int y, Cell player) ;
    bool checkCapture(int x, int y, Cell player);
    void printBoard() const;
    Cell getplayer() const;
    std::vector<std::pair<int, int>> collectWinningLine(int x, int y, int dx, int dy, Cell player, int limit) const;
    bool isVulnerableToCapture(int x, int y, Cell player) const;
    bool checkVulnerableDirection(int x, int y, int dx, int dy, Cell player) const;
    std::vector<std::string> buildStrip(int x, int y, int dx, int dy, Cell player) const;
    bool stripHasFreeThree(std::vector<std::string> strip) const;
    bool isDoubleThree(int x, int y, Cell player) const;
    int getMaxAlignment(int x, int y, Cell player) const;
    int getFreedom(int x, int y, int dx, int dy, int forwardCount, int backwardCount, Cell player, int length) const;
    const std::vector<std::pair<int, int>>& getPlacedStones() const;

};

#endif