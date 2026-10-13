#include "../include/MoveGenerator.hpp"
#include <algorithm>
#include <set>
#include <utility>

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
                moves.push_back({row,
                                 column,
                                 CellOrder::Empty});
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
            moves.push_back({center, center, CellOrder::Empty});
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
                moves.push_back({row, column, CellOrder::Empty});
            }
        }
    }

    return moves;
}

int countFourWinningCells(const Board &board, int row, int column, CellPlayer player)
{
    const int directions[][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}};

    std::set<std::pair<int, int>> winningCells;

    for (const auto &direction : directions)
    {
        int rowStep = direction[0];
        int columnStep = direction[1];

        for (int startOffset = -4; startOffset <= 0; startOffset++)
        {
            int playerCount = 0;
            int emptyCount = 0;
            int emptyRow = -1;
            int emptyColumn = -1;
            bool validWindow = true;

            for (int index = 0; index < 5; index++)
            {
                int currentRow = row + (startOffset + index) * rowStep;

                int currentColumn = column + (startOffset + index) * columnStep;

                if (!Board::isInside(currentRow, currentColumn))
                {
                    validWindow = false;
                    break;
                }

                CellPlayer cell = board.getCell(currentRow, currentColumn);

                if (cell == player)
                {
                    playerCount++;
                }
                else if (cell == CellPlayer::Empty)
                {
                    emptyCount++;
                    emptyRow = currentRow;
                    emptyColumn = currentColumn;
                }
                else
                {
                    validWindow = false;
                    break;
                }
            }

            if (validWindow && playerCount == 4 && emptyCount == 1 &&
                Game::isLegalMove(board, emptyRow, emptyColumn, player))
            {
                winningCells.insert({emptyRow, emptyColumn});
            }
        }
    }

    return static_cast<int>(winningCells.size());
}

std::vector<Move> MoveGenerator::generateOrderMoves(const Game &game)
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
            moves.push_back({center, center, CellOrder::Empty});
        }
        return moves;
    }

    const Board &board = game.getBoard();
    CellPlayer player = game.getCurrentPlayerCell();
    CellPlayer opponent = (game.getCurrentPlayerCell() == CellPlayer::Black) ? CellPlayer::White : CellPlayer::Black;

    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int column = 0; column < BOARD_SIZE; column++)
        {
            if (!board.isEmptyCell(row, column))
                continue;

            if (!hasNearbyStone(board, row, column, 2))
                continue;

            if (!Game::isLegalMove(board, row, column, player))
                continue;

            Game simulation = game;
            Board playerBoard = board;
            playerBoard.setCell(row, column, player);

            Board opponentBoard = board;
            opponentBoard.setCell(row, column, opponent);

            if (!simulation.playMove(row, column))
                continue;

            if (simulation.getGameStatus() != GameStatus::Playing &&
                simulation.getWinnerCell() == player)
            {
                moves.push_back({row, column, CellOrder::Win});
                continue;
            }

            if (Game::isLegalMove(board, row, column, opponent) &&
                Rules::hasFive(opponentBoard, row, column, opponent))
            {
                moves.push_back({row, column, CellOrder::Block});
                continue;
            }

            const Board &resultBoard = simulation.getBoard();
            int winningCells = countFourWinningCells(resultBoard, row, column, player);
            if (winningCells >= 2)
            {
                moves.push_back({row, column, CellOrder::OpenFour});
                continue;
            }
            else if (winningCells == 1)
            {
                moves.push_back({row, column, CellOrder::Four});
                continue;
            }

            if (Rules::applyCaptures(playerBoard, row, column, player))
            {
                moves.push_back({row, column, CellOrder::Capture});
                continue;
            }

            if (Rules::countFreeThrees(playerBoard, row, column, player) >= 1)
            {
                moves.push_back({row, column, CellOrder::Three});
                continue;
            }
            moves.push_back({row, column, CellOrder::Nearby});
        }
    }
    std::sort(moves.begin(), moves.end(), [](const Move &a, const Move &b)
              { return static_cast<int>(a.order) < static_cast<int>(b.order); });

    return moves;
}