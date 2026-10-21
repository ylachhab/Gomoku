#include "../include/Evaluator.hpp"
#include <array>

namespace
{
    struct BoardLine
    {
        std::array<CellPlayer, BOARD_SIZE> cells{};
        std::array<int, BOARD_SIZE> boardIndices{};
        int length = 0;
    };

    // N rows + N columns + two sets of (2N - 1) diagonals.
    using BoardLines = std::array<BoardLine, 6 * BOARD_SIZE - 2>;

    void extractBoardLine(const Board &board, BoardLine &line,
                          int row, int column, int rowStep, int columnStep)
    {
        line.length = 0;
        while (Board::isInside(row, column))
        {
            line.cells[line.length] = board.getCell(row, column);
            line.boardIndices[line.length] = row * BOARD_SIZE + column;
            ++line.length;
            row += rowStep;
            column += columnStep;
        }
    }

    BoardLines extractBoardLines(const Board &board)
    {
        BoardLines lines;
        std::size_t next = 0;
        for (int index = 0; index < BOARD_SIZE; ++index)
        {
            extractBoardLine(board, lines[next++], index, 0, 0, 1); // Rows, left to right.
            extractBoardLine(board, lines[next++], 0, index, 1, 0); // Columns, top to bottom.
            extractBoardLine(board, lines[next++], 0, index, 1, 1); // Down-right diagonals from the top.
            extractBoardLine(board, lines[next++], 0, index, 1, -1); // Down-left diagonals from the top.
        }
        // Exclude the top corners here: those diagonals were already extracted.
        for (int row = 1; row < BOARD_SIZE; ++row)
        {
            extractBoardLine(board, lines[next++], row, 0, 1, 1);
            extractBoardLine(board, lines[next++], row, BOARD_SIZE - 1, 1, -1);
        }
        return lines;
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

    struct PatternScores
    {
        int black = 0;
        int white = 0;

        int forPlayer(CellPlayer player) const
        {
            return player == CellPlayer::Black ? black : white;
        }
    };

    struct PatternOptions
    {
        bool contiguous = true;
        bool brokenFours = true;
        bool brokenThrees = true;
    };

    void addScore(PatternScores &scores, CellPlayer player, int value)
    {
        if (player == CellPlayer::Black)
            scores.black += value;
        else if (player == CellPlayer::White)
            scores.white += value;
    }

    struct UncachedLegality
    {
        bool isLegal(const Board &board, int square, CellPlayer player)
        {
            return Game::isLegalMove(board, square / BOARD_SIZE, square % BOARD_SIZE, player);
        }
    };

    // Fixed-position benchmarks found no useful benefit from caching.
    using DefaultLegality = UncachedLegality;

    template <typename LegalityChecker>
    void scoreLegalGap(const Board &board, const BoardLine &line, int gap,
                       CellPlayer player, int weight, PatternScores &scores, LegalityChecker &legality)
    {
        // Other axes can make a matching pattern's gap illegal.
        const int square = line.boardIndices[gap];
        if (legality.isLegal(board, square, player))
            addScore(scores, player, weight);
    }

    template <typename LegalityChecker>
    PatternScores evaluateLine(const Board &board, const BoardLine &line, const PatternOptions &options,
                               LegalityChecker &legality)
    {
        PatternScores scores;
        for (int start = 0; start < line.length; ++start)
        {
            const CellPlayer player = line.cells[start];
            if (options.contiguous && player != CellPlayer::Empty &&
                (start == 0 || line.cells[start - 1] != player))
            {
                int end = start + 1;
                while (end < line.length && line.cells[end] == player)
                    ++end;
                int openEnds = 0;
                if (start > 0 && line.cells[start - 1] == CellPlayer::Empty)
                    ++openEnds;
                if (end < line.length && line.cells[end] == CellPlayer::Empty)
                    ++openEnds;
                addScore(scores, player, patternScore(end - start, openEnds));
            }

            // X.XXX, XX.XX, XXX.X: both endpoints are stones of one color,
            // and the three interior cells contain exactly one empty gap.
            if (options.brokenFours && start + 5 <= line.length &&
                player != CellPlayer::Empty && line.cells[start + 4] == player)
            {
                int gap = -1;
                bool match = true;
                for (int offset = 1; offset <= 3; ++offset)
                {
                    const CellPlayer cell = line.cells[start + offset];
                    if (cell == CellPlayer::Empty && gap == -1)
                        gap = start + offset;
                    else if (cell != player)
                    {
                        match = false;
                        break;
                    }
                }
                if (match && gap != -1)
                    scoreLegalGap(board, line, gap, player, 30000, scores, legality);
            }

            // .XX.X. and .X.XX.: identify the color from the first stone
            // instead of checking the window separately for Black and White.
            if (options.brokenThrees && start + 6 <= line.length &&
                player == CellPlayer::Empty && line.cells[start + 5] == CellPlayer::Empty)
            {
                const CellPlayer color = line.cells[start + 1];
                if (color == CellPlayer::Empty || line.cells[start + 4] != color)
                    continue;
                int gap = -1;
                if (line.cells[start + 2] == color && line.cells[start + 3] == CellPlayer::Empty)
                    gap = start + 3;
                else if (line.cells[start + 2] == CellPlayer::Empty && line.cells[start + 3] == color)
                    gap = start + 2;
                if (gap != -1)
                    scoreLegalGap(board, line, gap, color, 3000, scores, legality);
            }
        }
        return scores;
    }

    template <typename LegalityChecker>
    PatternScores evaluateLinesUsing(const Board &board, const BoardLines &lines,
                                     const PatternOptions &options, LegalityChecker &legality)
    {
        PatternScores scores;
        for (const BoardLine &line : lines)
        {
            const PatternScores current = evaluateLine(board, line, options, legality);
            scores.black += current.black;
            scores.white += current.white;
        }
        return scores;
    }

    PatternScores evaluateLines(const Board &board, const BoardLines &lines, const PatternOptions &options)
    {
        DefaultLegality legality;
        return evaluateLinesUsing(board, lines, options, legality);
    }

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
int Evaluator::evaluateCaptureThreats(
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
            score += capturedPairs * 1000;
        }
    }

    return score;
}

int Evaluator::evaluatePatterns(const Board &board, CellPlayer player)
{
    return evaluateLines(board, extractBoardLines(board), PatternOptions{true, false, false}).forPlayer(player);
}

int Evaluator::evaluateBrokenFours(const Board &board, CellPlayer player)
{
    return evaluateLines(board, extractBoardLines(board), PatternOptions{false, true, false}).forPlayer(player);
}

int Evaluator::evaluateBrokenThrees(const Board &board, CellPlayer player)
{
    return evaluateLines(board, extractBoardLines(board), PatternOptions{false, false, true}).forPlayer(player);
}

int Evaluator::evaluateBrokenPatterns(const Board &board, CellPlayer player)
{
    const BoardLines lines = extractBoardLines(board);
    return evaluateLines(board, lines, PatternOptions{false, true, true}).forPlayer(player);
}

namespace
{
    template <typename LegalityChecker>
    int evaluatePositionUsing(const Game &game, CellPlayer aiPlayer, LegalityChecker &legality)
    {
        const CellPlayer opponent = aiPlayer == CellPlayer::Black ? CellPlayer::White : CellPlayer::Black;
        if (game.getWinnerCell() == aiPlayer)
            return Evaluator::WIN_SCORE;
        if (game.getWinnerCell() == opponent)
            return -Evaluator::WIN_SCORE;
        if (game.getGameStatus() == GameStatus::Draw)
            return 0;

        const Board &board = game.getBoard();
        // Reuse the same extracted lines for every pattern type and both players.
        const BoardLines lines = extractBoardLines(board);
        const PatternScores scores = evaluateLinesUsing(board, lines, PatternOptions{}, legality);
        int score = scores.forPlayer(aiPlayer) - scores.forPlayer(opponent);
        score += Evaluator::evaluateCaptureThreats(game, aiPlayer) - Evaluator::evaluateCaptureThreats(game, opponent);

        const int aiCaptures = aiPlayer == CellPlayer::Black ? game.getBlackCapturedStones() : game.getWhiteCapturedStones();
        const int opponentCaptures = opponent == CellPlayer::Black ? game.getBlackCapturedStones() : game.getWhiteCapturedStones();
        return score + (aiCaptures - opponentCaptures) * 500;
    }
}

int Evaluator::evaluate(const Game &game, CellPlayer aiPlayer)
{
    DefaultLegality legality;
    return evaluatePositionUsing(game, aiPlayer, legality);
}
