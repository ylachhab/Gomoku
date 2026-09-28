// #include <iostream>
// #include "../include/Board.hpp"
// #include "../include/Rules.hpp"
// #include "../include/Game.hpp"

// char printMoves(CellPlayer state)
// {
//     if (state == CellPlayer::Black)
//         return 'B';
//     else if (state == CellPlayer::White)
//         return 'W';
//     else
//         return '-';
// }

// int main()
// {
//     Game game;
//     const Board& board = game.getBoard();

//     game.playMove(0, 3);
//     game.playMove(1, 2);
//     game.playMove(1, 3);
//     game.playMove(1, 15);
//     game.playMove(2, 3);
//     game.playMove(1, 10);
//     game.playMove(3, 3);
//     game.playMove(1, 14);
//     game.playMove(1, 4);
//     game.playMove(3, 4);
//     game.playMove(4, 3);

//     // std::cout << Rules::countFreeThrees(board, 2, 3, CellPlayer::White) << std::endl;

//     std::cout << "Current Player: " << game.getCurrentPlayer() << std::endl;
//     std::cout << "Game Status:    " << game.getStatus() << std::endl;
//     std::cout << "Black Captured: " << game.getBlackCapturedStones() << std::endl;
//     std::cout << "White Captured: " << game.getWhiteCapturedStones() << std::endl;
//     std::cout << "Winner:         " << game.getWinner() << std::endl << std::endl;

//     for (int i = 0; i < BOARD_SIZE; i++)
//     {
//         for (int j = 0; j < BOARD_SIZE; j++)
//         {
//             std::cout << printMoves(board.getCell(i, j));
//         }
//         std::cout << '\n';
//     }

//     return 0;
// }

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
    // const Board& board = game.getBoard();

    // game.playMove(1, 1);
    // game.playMove(4, 0);
    // game.playMove(2, 2);
    // game.playMove(4, 1);
    // game.playMove(3, 3);
    // // game.playMove(4, 2);
    // // game.playMove(3, 4);

    // std::cout << Rules::countFreeThrees(board, 3, 3, CellPlayer::Black) << std::endl;

    Board board;

    board.setCell(2, 2, CellPlayer::Black);
    board.setCell(3, 3, CellPlayer::Black);
    // board.setCell(8, 8, CellPlayer::Black);

    // board.setCell(9, 10, CellPlayer::Black);
    // board.setCell(9, 11, CellPlayer::Black);
    // board.setCell(9, 8, CellPlayer::White);

    std::cout << "is free threes " << Rules::countFreeThrees(board, 4, 4, CellPlayer::Black) << std::endl;

    // if (Rules::createsDoubleFreeThree(board, 9, 9, CellPlayer::Black))
    //     std::cout << "is double free threes" << std::endl;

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