#include "../include/Evaluator.hpp"
#include "../include/Rules.hpp"
#include <iostream>

int Evaluator::evaluate(const Game &game, CellPlayer aiPlayer)
{
    CellPlayer opponent = (aiPlayer == CellPlayer::Black) ? CellPlayer::White : CellPlayer::Black;
    if (game.getWinnerCell() == aiPlayer)
        return 1000000;
    if (game.getWinnerCell() == opponent)
        return -1000000;
    if (game.getGameStatus() == GameStatus::Draw)
        return 0;

    int score = 0;

    int aiScore = evaluatePatterns(game.getBoard(), aiPlayer) + evaluateBrokenPatterns(game.getBoard(), aiPlayer);
    int opponentScore = evaluatePatterns(game.getBoard(), opponent) + evaluateBrokenPatterns(game.getBoard(), opponent);

    score += aiScore;
    score -= opponentScore;

    int aiCaptures = (aiPlayer == CellPlayer::Black) ? game.getBlackCapturedStones() : game.getWhiteCapturedStones();
    int opponentCaptures = (opponent == CellPlayer::Black) ? game.getBlackCapturedStones() : game.getWhiteCapturedStones();

    score += aiCaptures * 500;
    score -= opponentCaptures * 500;

    return score;
}

int patternScore(int length, int openEnds)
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

int Evaluator::evaluatePatterns(const Board &board, CellPlayer player)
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

int Evaluator::evaluateBrokenPatterns(const Board &board, CellPlayer player)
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
                // if (!Rules::createsDoubleFreeThree(board, currentRow, currentColumn, player))
                // {
                //     score += 3000;
                //     continue;
                // }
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