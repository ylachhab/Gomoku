#ifndef RULES_HPP
#define RULES_HPP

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
};

#endif // RULES_HPP