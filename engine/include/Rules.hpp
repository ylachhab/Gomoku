#ifndef RULES_HPP
#define RULES_HPP

#include <iostream>
#include "Board.hpp"

class Rules
{
private:
    static int countDirection(const Board &board, int row, int column,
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
    static bool checkCapture(const Board &board, int row, int column,
                             int rowStep, int columnStep, CellPlayer player, CellPlayer opponent)
    {
        int count = 0;

        while (Board::isInside(row, column) && board.getCell(row, column) == opponent && count != 2)
        {
            count++;
            row += rowStep;
            column += columnStep;
        }
        if (Board::isInside(row, column) && board.getCell(row, column) == player && count == 2)
            return true;
        return false;
    }
    static bool countForFreeThrees(const Board &board, int row, int column,
                                   int rowStep, int columnStep, CellPlayer player)
    {
        int count = 0;
        bool is = false;

        if (Board::isInside(row - rowStep, column - columnStep) && board.getCell(row - rowStep, column - columnStep) == CellPlayer::Empty)
        {

            is = true;
        }

        while (Board::isInside(row, column) && board.getCell(row, column) == player && count != 2)
        {

            count++;
            row += rowStep;
            column += columnStep;
        }

        if (Board::isInside(row, column) && board.getCell(row, column) == CellPlayer::Empty && is == true && count == 2)
        {
            return true;
        }
        return false;
    }

public:
    static bool hasFive(const Board &board, int row, int column, CellPlayer player)
    {
        if (!Board::isInside(row, column) || board.getCell(row, column) != player)
            return false;

        const int directions[][2] = {
            {0, 1},
            {1, 0},
            {1, 1},
            {1, -1}};

        for (const auto &direction : directions)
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
    static int applyCaptures(Board &board, int row, int column, CellPlayer player)
    {
        if (!Board::isInside(row, column) || board.getCell(row, column) != player)
            return 0;

        CellPlayer opponent;
        int capturedPairs = 0;
        const int directions[][2] = {
            {0, 1},
            {0, -1},
            {1, 0},
            {-1, 0},
            {1, 1},
            {-1, -1},
            {1, -1},
            {-1, 1}};

        if (CellPlayer::Black == player)
            opponent = CellPlayer::White;
        else if (CellPlayer::White == player)
            opponent = CellPlayer::Black;
        else
            return 0;

        for (const auto &direction : directions)
        {
            bool captured = checkCapture(board, row + direction[0], column + direction[1],
                                         direction[0], direction[1], player, opponent);
            if (captured)
            {
                board.setCell(row + direction[0], column + direction[1], CellPlayer::Empty);
                board.setCell(row + direction[0] * 2, column + direction[1] * 2, CellPlayer::Empty);
                capturedPairs++;
            }
        }

        return capturedPairs;
    }

    static int countFreeThrees(const Board &board, int row, int column, CellPlayer player)
    {
        if (!Board::isInside(row, column) || player == CellPlayer::Empty)
            return -1;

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
        int freeThreesNbr = 0;

        for (const auto &direction : directions)
        {
            bool freeThrees = countForFreeThrees(board, row + direction[0], column + direction[1],
                                                 direction[0], direction[1], player);
            if (freeThrees)
                freeThreesNbr++;
        }

        // if (board.getCell(row, column - 1) == player && board.getCell(row, column - 2) == player
        //     && board.getCell(row, column - 3) == CellPlayer::Empty && board.getCell(row, column + 1) == CellPlayer::Empty)
        //     return 10;

        return freeThreesNbr;
    }
};

#endif // RULES_HPP