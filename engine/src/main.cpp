#include <iostream>
#include "../include/Board.hpp"
#include "../include/Rules.hpp"
#include "../include/Game.hpp"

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
    // Game game;
    // const Board &board = game.getBoard();
    Board board;

    board.setCell(2, 2, CellPlayer::Black);
    board.setCell(3, 3, CellPlayer::Black);
    board.setCell(4, 4, CellPlayer::Black);
    board.setCell(5, 5, CellPlayer::Black);
    // board.setCell(3, 6, CellPlayer::Black);

    // board.setCell(2, 3, CellPlayer::Black);
    // board.setCell(1, 3, CellPlayer::White);
    // board.setCell(2, 1, CellPlayer::Black);
    // board.setCell(1, 0, CellPlayer::White);

    board.setCell(4, 5, CellPlayer::Black);
    board.setCell(4, 6, CellPlayer::White);

    // std::cout << game.playMove(board, 3, 2, CellPlayer::Black, CellPlayer::White) << std::endl;
    std::cout << Rules::canBreakFive(board, 6, 6, CellPlayer::Black, CellPlayer::White) << std::endl;

    // for (int i = 0; i < BOARD_SIZE; i++)
    // {
    //     for (int j = 0; j < BOARD_SIZE; j++)
    //     {
    //         std::cout << printMoves(board.getCell(i, j));
    //     }
    //     std::cout << '\n';
    // }

    return 0;
}