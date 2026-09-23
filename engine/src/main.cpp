#include <iostream>
#include "../include/Board.hpp"
#include "../include/Rules.hpp"

char printMoves(CellPlayer state)
{
    if (state == CellPlayer::Black)
        return 'B';
    else if (state == CellPlayer::White)
        return 'W';
    else
        return '-';
}

int main()
{
    Board board;
    // board.placeStone(4, 3, CellPlayer::White);
    // board.placeStone(4, 4, CellPlayer::White);
    // board.placeStone(4, 5, CellPlayer::White);
    // board.placeStone(4, 6, CellPlayer::White);
    // board.placeStone(4, 7, CellPlayer::White);
    board.placeStone(4, 3, CellPlayer::White);
    board.placeStone(5, 3, CellPlayer::White);
    board.placeStone(6, 3, CellPlayer::White);
    board.placeStone(7, 3, CellPlayer::White);
    board.placeStone(8, 3, CellPlayer::White);
    std::cout << Rules::hasFive(board, 6, 3, CellPlayer::White) << '\n';
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            std::cout << printMoves(board.getCell(i, j));
        }
        std::cout << '\n';
    }
    return 0;
}