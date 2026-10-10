#include "../include/MoveGenerator.hpp"

bool MoveGenerator::hasNearbyStone(const Board &board, int row, int column, int radius)
{
    for (int rowStep = -radius; rowStep <= radius; rowStep++)
    {
        for (int columnStep = -radius; columnStep <= radius; columnStep++)
        {
            if (rowStep == 0 && columnStep == 0)
                continue;

            int nearbyRow = row + rowStep;
            int nearbyColumn = column + columnStep;

            if (!Board::isInside(nearbyRow, nearbyColumn))
                continue;

            if (board.getCell(nearbyRow, nearbyColumn) != CellPlayer::Empty)
                return true;
        }
    }

    return false;
}

std::vector<Move> MoveGenerator::generateLegalMoves(const Game &game)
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

std::vector<Move> MoveGenerator::generateCandidateMoves(const Game &game)
{
    std::vector<Move> moves;

    if (game.getGameStatus() != GameStatus::Playing)
        return moves;

    if (game.getBoard().isBoardEmpty())
    {
        int center = BOARD_SIZE / 2;
        if (game.isLegalMove(
                game.getBoard(),
                center,
                center,
                game.getCurrentPlayerCell()))
        {
            moves.push_back({center, center});
        }
        return moves;
    }

    const Board &board = game.getBoard();
    CellPlayer player = game.getCurrentPlayerCell();

    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int column = 0; column < BOARD_SIZE; column++)
        {
            if (board.isEmptyCell(row, column) &&
                hasNearbyStone(board, row, column, 2) &&
                Game::isLegalMove(board, row, column, player))
            {
                moves.push_back({row, column});
            }
        }
    }

    return moves;
}