#include <iostream>
#include "../../engine/include/Board.hpp"
#include "../../engine/include/Rules.hpp"
#include "../../engine/include/Game.hpp"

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
    // Board board;
    // horizontal
    //  board.placeStone(4, 3, CellPlayer::White);
    //  board.placeStone(4, 4, CellPlayer::White);
    //  board.placeStone(4, 5, CellPlayer::White);
    //  board.placeStone(4, 6, CellPlayer::White);
    //  board.placeStone(4, 7, CellPlayer::White);
    //  board.placeStone(4, 8, CellPlayer::White);

    // vertical
    //  board.placeStone(4, 3, CellPlayer::White);
    //  board.placeStone(5, 3, CellPlayer::White);
    //  board.placeStone(6, 3, CellPlayer::White);
    //  board.placeStone(7, 3, CellPlayer::White);
    //  board.placeStone(8, 3, CellPlayer::White);
    //  board.placeStone(9, 3, CellPlayer::White);

    // diagonal
    //  board.placeStone(1, 4, CellPlayer::White);
    //  board.placeStone(2, 3, CellPlayer::White);
    //  board.placeStone(3, 2, CellPlayer::White);
    //  board.placeStone(4, 1, CellPlayer::White);
    //  board.placeStone(5, 0, CellPlayer::White);

    // board.placeStone(4, 4, CellPlayer::White);
    // board.placeStone(3, 3, CellPlayer::White);
    // board.placeStone(2, 2, CellPlayer::White);
    // board.placeStone(1, 1, CellPlayer::White);
    // board.placeStone(0, 0, CellPlayer::White);
    // std::cout << Rules::hasFive(board, 4, 4, CellPlayer::White) << '\n';

    // horizontal
    // board.placeStone(4, 1, CellPlayer::Black);
    // board.placeStone(4, 2, CellPlayer::Black);
    // board.placeStone(4, 3, CellPlayer::White);
    // board.placeStone(4, 4, CellPlayer::White);
    // board.placeStone(4, 5, CellPlayer::Black);
    
    // board.placeStone(4, 8, CellPlayer::Black);
    // board.placeStone(4, 7, CellPlayer::White);
    // board.placeStone(4, 6, CellPlayer::White);
    // board.placeStone(4, 5, CellPlayer::Black);

    // vertical
    // board.placeStone(4, 5, CellPlayer::Black);
    // board.placeStone(3, 5, CellPlayer::White);
    // board.placeStone(2, 5, CellPlayer::White);
    // board.placeStone(1, 5, CellPlayer::Black);
    
    // board.placeStone(4, 5, CellPlayer::Black);
    // board.placeStone(5, 5, CellPlayer::White);
    // board.placeStone(6, 5, CellPlayer::White);
    // board.placeStone(7, 5, CellPlayer::Black);

    // diagonal
    // board.placeStone(4, 5, CellPlayer::Black);
    // board.placeStone(3, 6, CellPlayer::White);
    // board.placeStone(2, 7, CellPlayer::White);
    // board.placeStone(1, 8, CellPlayer::Black);

    // board.placeStone(4, 5, CellPlayer::Black);
    // board.placeStone(5, 6, CellPlayer::White);
    // board.placeStone(6, 7, CellPlayer::White);
    // board.placeStone(7, 8, CellPlayer::Black);
    
    // board.placeStone(4, 5, CellPlayer::Black);
    // board.placeStone(3, 4, CellPlayer::White);
    // board.placeStone(2, 3, CellPlayer::White);
    // board.placeStone(1, 2, CellPlayer::Black);

    // board.placeStone(4, 5, CellPlayer::Black);
    // board.placeStone(5, 4, CellPlayer::White);
    // board.placeStone(6, 3, CellPlayer::White);
    // board.placeStone(-7, -2, CellPlayer::Black);
    // std::cout << Rules::applyCaptures(board, 4, 5, CellPlayer::Black) << '\n';
    Game game;
    Board board = game.getBoard();
    game.playMove(0, 0);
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