//printBoard.cpp
#include <iostream>
#include "../include/printBoard.hpp"

char printMoves(CellPlayer state)
{
    if (state == CellPlayer::Black)
        return 'B';
    else if (state == CellPlayer::White)
        return 'W';
    else
        return '-';
}

void printBoard(Board const &board) {
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            std::cout << printMoves(board.getCell(i, j));
        }
        std::cout << '\n';
    }
}