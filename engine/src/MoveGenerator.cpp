#include "../include/MoveGenerator.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <set>
#include <utility>

namespace
{
    int scoreQuietMove(const Game &game, int row, int column)
    {
        const Board &board = game.getBoard();
        const CellPlayer player = game.getCurrentPlayerCell();
        const CellPlayer opponent = player == CellPlayer::Black ? CellPlayer::White : CellPlayer::Black;
        const int opponentCaptures = opponent == CellPlayer::Black
            ? game.getBlackCapturedStones() : game.getWhiteCapturedStones();
        const int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        const int weights[] = {0, 0, 8, 64, 512, 4096};
        int score = 0;

        for (const auto &direction : directions)
        {
            // Read only the four axes through this square. No board copies,
            // move simulations or full evaluator calls are needed for ranking.
            std::array<CellPlayer, 9> cells{};
            std::array<bool, 9> inside{};
            for (int offset = -4; offset <= 4; ++offset)
            {
                const int r = row + offset * direction[0];
                const int c = column + offset * direction[1];
                inside[offset + 4] = Board::isInside(r, c);
                if (inside[offset + 4])
                    cells[offset + 4] = board.getCell(r, c);
            }

            // Each five-cell window contains the proposed square at index 4.
            // Reward our development and occupying the opponent's useful gaps.
            int own = 0;
            int enemy = 0;
            for (int index = 0; index < 5; ++index)
            {
                if (cells[index] == player)
                    ++own;
                else if (cells[index] == opponent)
                    ++enemy;
            }
            for (int start = 0; start <= 4; ++start)
            {
                if (inside[start] && inside[start + 4])
                {
                    if (enemy == 0)
                        score += weights[own + 1];
                    if (own == 0)
                        score += weights[enemy + 1];
                }
                if (start < 4)
                {
                    // Slide the window: remove one cell and add one, instead
                    // of recounting all five cells for every starting point.
                    if (cells[start] == player)
                        --own;
                    else if (cells[start] == opponent)
                        --enemy;
                    if (cells[start + 5] == player)
                        ++own;
                    else if (cells[start + 5] == opponent)
                        ++enemy;
                }
            }

            // Occupying the capture square prevents an opponent capture.
            // Defending against their fifth pair gets the highest quiet score.
            for (int sign : {-1, 1})
                if (inside[4 + sign * 3] &&
                    cells[4 + sign] == player && cells[4 + sign * 2] == player &&
                    cells[4 + sign * 3] == opponent)
                    score += opponentCaptures >= 8 ? 100000 : 1000;
        }
        return score;
    }

    bool orderedMoveComesFirst(const Move &first, const Move &second)
    {
        if (first.order != second.order)
            return static_cast<int>(first.order) < static_cast<int>(second.order);
        if (first.order == CellOrder::Nearby && first.quietScore != second.quietScore)
            return first.quietScore > second.quietScore;
        if (first.order == CellOrder::Nearby)
        {
            const int center = BOARD_SIZE / 2;
            const int firstDistance = (first.row - center) * (first.row - center) +
                                      (first.column - center) * (first.column - center);
            const int secondDistance = (second.row - center) * (second.row - center) +
                                       (second.column - center) * (second.column - center);
            if (firstDistance != secondDistance)
                return firstDistance < secondDistance;
        }
        // Explicit ties make repeated runs deterministic.
        if (first.row != second.row)
            return first.row < second.row;
        return first.column < second.column;
    }
}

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
            if (Game::isLegalMove(board, row, column, player))
            {
                moves.push_back({row, column, CellOrder::Empty});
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
        if (game.isLegalMove(game.getBoard(), center, center, game.getCurrentPlayerCell()))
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
            if (board.isEmptyCell(row, column) && hasNearbyStone(board, row, column, 2) &&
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
    const int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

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
        if (game.isLegalMove(game.getBoard(), center, center, game.getCurrentPlayerCell()))
        {
            moves.push_back({center, center, CellOrder::Empty});
        }
        return moves;
    }

    const Board &board = game.getBoard();
    CellPlayer player = game.getCurrentPlayerCell();
    CellPlayer opponent =
        (game.getCurrentPlayerCell() == CellPlayer::Black) ? CellPlayer::White : CellPlayer::Black;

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

            if (Rules::countFreeThrees(board, row, column, player) >= 1)
            {
                moves.push_back({row, column, CellOrder::Three});
                continue;
            }
            moves.push_back({row, column, CellOrder::Nearby, scoreQuietMove(game, row, column)});
        }
    }
    std::sort(moves.begin(), moves.end(), orderedMoveComesFirst);

    return moves;
}
