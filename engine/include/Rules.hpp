#ifndef RULES_HPP
#define RULES_HPP

#include "Board.hpp"

class Rules
{
public:
    // static int findWin(const Board& board, int start, int end, CellPlayer player, int count) {
    //     for (int i = start; i < BOARD_SIZE; i++) {
    //         if (board.getCell(end, i) == player)
    //             count++;
    //         else
    //             break;
    //     }
    //     return count
    // }
    static bool hasFive(const Board& board, int row, int column, CellPlayer player){
        if (board.getCell(row, column) != player)
            return false;
        int countLineStone = 0;
        // horizontal
        // countLineStone = findWin(board, column, row, player, countLineStone);
        for (int i = column; i < BOARD_SIZE; i++)
        {
            if (board.getCell(row, i) == player)
                countLineStone++;
            else
                break;
        }
        if (countLineStone >= 5)
            return true;
        // countLineStone = findWin(board, column, row, player, countLineStone);
        for (int i = column - 1; i >= 0; i--)
        {
            if (board.getCell(row, i) == player)
                countLineStone++;
            else
                break;
        }
        if (countLineStone >= 5)
            return true;
        // vertical
        countLineStone = 0;
        for (int i = row; i < BOARD_SIZE; i++)
        {
            if (board.getCell(i, column) == player)
                countLineStone++;
            else
                break;
        }
        if (countLineStone >= 5)
            return true;
        for (int i = row - 1; i >= 0; i--)
        {
            if (board.getCell(i, column) == player)
                countLineStone++;
            else
                break;
        }
        if (countLineStone >= 5)
            return true;
        return countLineStone >= 5;
    }
};

#endif // RULES_HPP