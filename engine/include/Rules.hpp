#ifndef RULES_HPP
#define RULES_HPP

#include <iostream>
#include "Board.hpp"

class Rules
{
private:
    static int countDirection(const Board& board, int row, int column,
                              int rowStep, int columnStep, CellPlayer player)
    {
        int count = 0;

        while (Board::isInside(row, column) && board.getCell(row, column) == player)
        {
            count++;
            row += rowStep;
            column += columnStep;
        }
        return count;
    }
    static bool checkCapture(const Board& board, int row, int column,
                              int rowStep, int columnStep, CellPlayer player, CellPlayer opponent)
    {
        int count = 0;

        // std::cout << (int)board.getCell(row, column);
        std::cout << row << ' ' << column << "| ";
        while (Board::isInside(row, column) && board.getCell(row, column) == opponent && count != 2)
        {
            count++;
            row += rowStep;
            column += columnStep;
        }
        // std::cout << count;
        if (Board::isInside(row, column) && board.getCell(row, column) == player && count == 2)
            return true;
        return false;
    }

public:
    static bool hasFive(const Board& board, int row, int column, CellPlayer player)
    {
        if (board.getCell(row, column) != player)
            return false;

        const int directions[][2] = {
            {0, 1},
            {1, 0},
            {1, 1},
            {1, -1}
        };

        for (const auto& direction : directions)
        {
            int count = countDirection(board, row, column,
                                       direction[0], direction[1], player);
            count += countDirection(board, row - direction[0], column - direction[1],
                                    -direction[0], -direction[1], player);
            if (count >= 5)
                return true;
        }
        return false;
    }
    static std::string isCaptured(const Board& board, int row, int column, CellPlayer player) {
        CellPlayer opponent;
        const int directions[][2] = {
            {0, 1},
            {0, -1},
            {1, 0},
            {-1, 0},
            {1, 1},
            {-1, -1},
            {1, -1},
            {-1, 1}
        };

        if (CellPlayer::Black == player)
            opponent = CellPlayer::White;
        else if (CellPlayer::White == player)
            opponent = CellPlayer::Black;
        else
            return "empty";

        for (const auto& direction : directions)
        {
            bool count = checkCapture(board, row  + direction[0], column  + direction[1],
                                       direction[0], direction[1], player, opponent);
            if (count)
                return "it's work";
        }
        
        if (Board::isInside(row - 1, column) && Board::isInside(row - 2, column) && Board::isInside(row - 3, column)
            && board.getCell(row - 1, column) == opponent && board.getCell(row - 2, column) == opponent && board.getCell(row - 3, column) == player)
            return "capture1";
        if (Board::isInside(row + 1, column) && Board::isInside(row + 2, column) && Board::isInside(row + 3, column)
            && board.getCell(row + 1, column) == opponent && board.getCell(row + 2, column) == opponent && board.getCell(row + 3, column) == player)
            return "capture2";
        if (Board::isInside(row, column  + 1 ) && Board::isInside(row, column + 2) && Board::isInside(row, column + 3)
            && board.getCell(row, column + 1) == opponent && board.getCell(row, column + 2) == opponent && board.getCell(row, column + 3) == player)
            return "capture3";
        if (Board::isInside(row, column  - 1 ) && Board::isInside(row, column - 2) && Board::isInside(row, column - 3)
            && board.getCell(row, column - 1) == opponent && board.getCell(row, column - 2) == opponent && board.getCell(row, column - 3) == player)
            return "capture4";
        if (Board::isInside(row, column  - 1 ) && Board::isInside(row, column - 2) && Board::isInside(row, column - 3)
            && board.getCell(row, column - 1) == opponent && board.getCell(row, column - 2) == opponent && board.getCell(row, column - 3) == player)
            return "capture4";
        return "true";
    }
};

#endif // RULES_HPP