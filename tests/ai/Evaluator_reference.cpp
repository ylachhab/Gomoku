#include "Evaluator_reference.hpp"
#include "../../engine/include/Rules.hpp"
#include "../../engine/include/MoveGenerator.hpp"
#include <array>

int EvaluatorReference::evaluate(const Game &game, CellPlayer aiPlayer)
{
    CellPlayer opponent = (aiPlayer == CellPlayer::Black) ? CellPlayer::White : CellPlayer::Black;
    if (game.getWinnerCell() == aiPlayer)
        return EvaluatorReference::WIN_SCORE;
    if (game.getWinnerCell() == opponent)
        return -EvaluatorReference::WIN_SCORE;
    if (game.getGameStatus() == GameStatus::Draw)
        return 0;

    int score = 0;

    const Board &board = game.getBoard();

    int aiCaptures = (aiPlayer == CellPlayer::Black) ? game.getBlackCapturedStones() : game.getWhiteCapturedStones();
    int opponentCaptures = (opponent == CellPlayer::Black) ? game.getBlackCapturedStones() : game.getWhiteCapturedStones();

    score += evaluatePatterns(board, aiPlayer);
    score += evaluateBrokenPatterns(board, aiPlayer);
    score += evaluateCaptureThreats(game, aiPlayer);

    score -= evaluatePatterns(board, opponent);
    score -= evaluateBrokenPatterns(board, opponent);
    score -= evaluateCaptureThreats(game, opponent);

    score += aiCaptures * 500;
    score -= opponentCaptures * 500;

    return score;
}

int EvaluatorReference::patternScore(int length, int openEnds)
{
    if (length >= 5)
        return 200000;
    if (length == 4)
    {
        if (openEnds == 2)
            return 100000;
        if (openEnds == 1)
            return 10000;
    }
    if (length == 3)
    {
        if (openEnds == 2)
            return 5000;
        if (openEnds == 1)
            return 500;
    }
    if (length == 2 && openEnds == 2)
        return 100;
    return 0;
}

namespace
{
    int countPotentialCapturePairs(
        const Board &board,
        int row,
        int column,
        CellPlayer player)
    {
        if (!board.isEmptyCell(row, column))
            return 0;

        const CellPlayer opponent =
            player == CellPlayer::Black
                ? CellPlayer::White
                : CellPlayer::Black;

        const int directions[][2] = {
            {-1, -1},
            {-1, 0},
            {-1, 1},
            {0, -1},
            {0, 1},
            {1, -1},
            {1, 0},
            {1, 1}};

        int capturedPairs = 0;

        for (const auto &direction : directions)
        {
            const int rowStep = direction[0];
            const int columnStep = direction[1];

            const int firstRow = row + rowStep;
            const int firstColumn = column + columnStep;

            const int secondRow = row + rowStep * 2;
            const int secondColumn = column + columnStep * 2;

            const int anchorRow = row + rowStep * 3;
            const int anchorColumn = column + columnStep * 3;

            if (!Board::isInside(firstRow, firstColumn) ||
                !Board::isInside(secondRow, secondColumn) ||
                !Board::isInside(anchorRow, anchorColumn))
            {
                continue;
            }

            if (board.getCell(firstRow, firstColumn) == opponent &&
                board.getCell(secondRow, secondColumn) == opponent &&
                board.getCell(anchorRow, anchorColumn) == player)
            {
                ++capturedPairs;
            }
        }

        return capturedPairs;
    }
}
int EvaluatorReference::evaluateCaptureThreats(
    const Game &game,
    CellPlayer player)
{
    const Board &board = game.getBoard();
    int score = 0;

    for (int row = 0; row < BOARD_SIZE; ++row)
    {
        for (int column = 0; column < BOARD_SIZE; ++column)
        {
            if (!board.isEmptyCell(row, column))
                continue;

            const int capturedPairs =
                countPotentialCapturePairs(
                    board,
                    row,
                    column,
                    player);

            if (capturedPairs == 0)
                continue;

            // Check legality only when the move can capture.
            if (!Game::isLegalMove(
                    board,
                    row,
                    column,
                    player))
            {
                continue;
            }

            score += capturedPairs * 1000;
        }
    }

    return score;
}

// int EvaluatorReference::evaluateCaptureThreats(const Game &game, CellPlayer player)
// {
//     int score = 0;
//     Board board = game.getBoard();

//     for (int row = 0; row < BOARD_SIZE; row++)
//     {
//         for (int column = 0; column < BOARD_SIZE; column++)
//         {
//             if (!board.isEmptyCell(row, column))
//                 continue;

//             if (!Game::isLegalMove(board, row, column, player))
//                 continue;

//             Board simulatedBoard = board;

//             if (!simulatedBoard.placeStone(row, column, player))
//                 continue;

//             int captures = Rules::applyCaptures(simulatedBoard, row, column, player);

//             score += captures * 1000;
//         }
//     }
//     return score;
// }

int EvaluatorReference::evaluatePatterns(const Board &board, CellPlayer player)
{
    int score = 0;
    const int directions[][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}};

    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int column = 0; column < BOARD_SIZE; column++)
        {
            if (board.getCell(row, column) != player)
                continue;

            for (const auto &direction : directions)
            {
                int rowStep = direction[0];
                int columnStep = direction[1];
                int previousRow = row - rowStep;
                int previousColumn = column - columnStep;

                if (Board::isInside(previousRow, previousColumn) && board.getCell(previousRow, previousColumn) == player)
                    continue;

                int length = 0;
                int openEnds = 0;
                int currentRow = row;
                int currentColumn = column;
                while (Board::isInside(currentRow, currentColumn) && board.getCell(currentRow, currentColumn) == player)
                {
                    length++;
                    currentRow += rowStep;
                    currentColumn += columnStep;
                }

                if (Board::isInside(currentRow, currentColumn) && board.getCell(currentRow, currentColumn) == CellPlayer::Empty)
                    openEnds++;
                if (Board::isInside(previousRow, previousColumn) && board.getCell(previousRow, previousColumn) == CellPlayer::Empty)
                    openEnds++;
                score += patternScore(length, openEnds);
            }
        }
    }
    return score;
}

namespace
{
    struct BrokenThreePattern
    {
        std::array<CellPlayer, 6> cells;
        int gapIndex;
    };
    struct BrokenFourPattern
    {
        std::array<CellPlayer, 5> cells;
        int gapIndex;
    };
}

int EvaluatorReference::evaluateBrokenFours(const Board &board, CellPlayer player)
{
    int score = 0;
    const std::array<BrokenThreePattern, 3> patterns = {{
        {{player,
          CellPlayer::Empty,
          player,
          player, player},
         1}, // X . X X X
        {{player,
          player,
          CellPlayer::Empty,
          player, player},
         2}, // X X . X X
        {{
             player,
             player,
             player,
             CellPlayer::Empty,
             player,
         },
         3}, // X X X . X

    }}; // . X . X X .

    const int directions[][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}};
    for (const auto &pattern : patterns)
    {
        for (int row = 0; row < BOARD_SIZE; row++)
        {
            for (int column = 0; column < BOARD_SIZE; column++)
            {
                for (const auto &direction : directions)
                {
                    int rowStep = direction[0];
                    int columnStep = direction[1];

                    bool match = true;
                    for (int index = 0; index < 5; index++)
                    {
                        int currentRow = row + index * rowStep;
                        int currentColumn = column + index * columnStep;

                        if (!Board::isInside(currentRow, currentColumn) ||
                            board.getCell(currentRow, currentColumn) != pattern.cells[index])
                        {
                            match = false;
                            break;
                        }
                    }

                    if (match)
                    {
                        int gapRow =
                            row + pattern.gapIndex * rowStep;

                        int gapColumn =
                            column + pattern.gapIndex * columnStep;

                        if (Game::isLegalMove(
                                board,
                                gapRow,
                                gapColumn,
                                player))
                        {
                            score += 30000;
                        }
                    }
                }
            }
        }
    }
    return score;
}

int EvaluatorReference::evaluateBrokenThrees(const Board &board, CellPlayer player)
{
    int score = 0;
    const std::array<BrokenThreePattern, 2> patterns = {{{{CellPlayer::Empty,
                                                           player,
                                                           player,
                                                           CellPlayer::Empty,
                                                           player,
                                                           CellPlayer::Empty},
                                                          3}, //. X X . X .

                                                         {{CellPlayer::Empty,
                                                           player,
                                                           CellPlayer::Empty,
                                                           player,
                                                           player,
                                                           CellPlayer::Empty},
                                                          2}}}; // . X . X X .

    const int directions[][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}};
    for (const auto &pattern : patterns)
    {
        for (int row = 0; row < BOARD_SIZE; row++)
        {
            for (int column = 0; column < BOARD_SIZE; column++)
            {
                for (const auto &direction : directions)
                {
                    int rowStep = direction[0];
                    int columnStep = direction[1];

                    bool match = true;
                    for (int index = 0; index < 6; index++)
                    {
                        int currentRow = row + index * rowStep;
                        int currentColumn = column + index * columnStep;

                        if (!Board::isInside(currentRow, currentColumn) ||
                            board.getCell(currentRow, currentColumn) != pattern.cells[index])
                        {
                            match = false;
                            break;
                        }
                    }

                    if (match)
                    {
                        int gapRow =
                            row + pattern.gapIndex * rowStep;

                        int gapColumn =
                            column + pattern.gapIndex * columnStep;

                        if (Game::isLegalMove(
                                board,
                                gapRow,
                                gapColumn,
                                player))
                        {
                            score += 3000;
                        }
                    }
                }
            }
        }
    }
    return score;
}

int EvaluatorReference::evaluateBrokenPatterns(const Board &board, CellPlayer player)
{
    return evaluateBrokenFours(board, player) +
           evaluateBrokenThrees(board, player);
}
