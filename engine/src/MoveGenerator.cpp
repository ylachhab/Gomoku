#include "../include/MoveGenerator.hpp"

std::vector<Move> MoveGenerator::generateLegalMoves(
    const Game &game)
{
    std::vector<Move> moves;

    if (game.getGameStatus() != GameStatus::Playing)
        return moves;

    const Board &board = game.getBoard();
    CellPlayer player = game.getCurrentPlayerCell();

    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int column = 0; column < BOARD_SIZE; column++)
        {
            if (Game::isLegalMove(
                    board,
                    row,
                    column,
                    player))
            {
                moves.push_back({row, column});
            }
        }
    }

    return moves;
}