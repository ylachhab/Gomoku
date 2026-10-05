#ifndef RULES_HPP
#define RULES_HPP

#include <iostream>
#include <vector>
#include "Board.hpp"

class Rules
{
private:
    static int countDirection(const Board &board, int row, int column,
                              int rowStep, int columnStep, CellPlayer player)
    {
        int count = 0;

        while (Board::isInside(row, column) && board.getCell(row, column) == player)
        {
            count++;
            row += rowStep;
            column += columnStep;
        }
        return count;
    }
    static bool checkCapture(const Board &board, int row, int column,
                             int rowStep, int columnStep, CellPlayer player, CellPlayer opponent)
    {
        int count = 0;

        while (Board::isInside(row, column) && board.getCell(row, column) == opponent && count != 2)
        {
            count++;
            row += rowStep;
            column += columnStep;
        }
        if (Board::isInside(row, column) && board.getCell(row, column) == player && count == 2)
            return true;
        return false;
    }
    static bool checkCaptureBreakFive(const Board &board, int row, int column,
                                      int rowStep, int columnStep, CellPlayer player, CellPlayer opponent)
    {

        if (Board::isInside(row, column) && Board::isInside(row + rowStep, column + columnStep) && Board::isInside(row + 2 * rowStep, column + 2 * columnStep) &&
            Board::isInside(row - 1 * rowStep, column - 1 * columnStep) && board.getCell(row, column) == player && board.getCell(row + rowStep, column + columnStep) == player &&
            board.getCell(row + 2 * rowStep, column + 2 * columnStep) == opponent && board.getCell(row - 1 * rowStep, column - 1 * columnStep) == CellPlayer::Empty)
        {
            return true;
        }
        return false;
    }

    static bool createsOpenFour(
        const Board &board,
        int row,
        int column,
        int extensionOffset,
        int rowStep,
        int columnStep,
        CellPlayer player)
    {
        /*
            Examine every six-cell window on this axis that could contain
            both the proposed move and the extension:

                Empty Player Player Player Player Empty
        */

        for (int startOffset = -4; startOffset <= -1; startOffset++)
        {
            // Both moves must be among the four stones, not the empty ends.
            bool containsOriginalMove =
                startOffset + 1 <= 0 && 0 <= startOffset + 4;

            bool containsExtension =
                startOffset + 1 <= extensionOffset &&
                extensionOffset <= startOffset + 4;

            if (!containsOriginalMove || !containsExtension)
                continue;

            bool validWindow = true;

            for (int index = 0; index < 6; index++)
            {
                int offset = startOffset + index;
                int currentRow = row + offset * rowStep;
                int currentColumn = column + offset * columnStep;

                if (!Board::isInside(currentRow, currentColumn))
                {
                    validWindow = false;
                    break;
                }

                CellPlayer expected;

                if (index == 0 || index == 5)
                    expected = CellPlayer::Empty;
                else
                    expected = player;

                if (board.getCell(currentRow, currentColumn) != expected)
                {
                    validWindow = false;
                    break;
                }
            }

            if (validWindow)
                return true;
        }

        return false;
    }

    static bool createsFreeThreeOnAxis(
        Board &board,
        int row,
        int column,
        int rowStep,
        int columnStep,
        CellPlayer player)
    {
        /*
            Try placing one additional stone along this axis.
            If that creates an open four, the current position contains
            a free-three on this axis.
        */

        for (int offset = -3; offset <= 3; offset++)
        {

            if (offset == 0)
                continue;

            int extensionRow = row + offset * rowStep;
            int extensionColumn = column + offset * columnStep;

            if (!board.isEmptyCell(extensionRow, extensionColumn))
                continue;

            board.setCell(extensionRow, extensionColumn, player);

            bool openFour = createsOpenFour(
                board,
                row,
                column,
                offset,
                rowStep,
                columnStep,
                player);

            // Undo the simulated extension.
            board.setCell(
                extensionRow,
                extensionColumn,
                CellPlayer::Empty);

            if (openFour)
                return true;
        }

        return false;
    }

public:
    static bool hasAnyFive(const Board &board, CellPlayer player)
    {
        if (player == CellPlayer::Empty)
            return false;

        for (int row = 0; row < BOARD_SIZE; row++)
        {
            for (int column = 0; column < BOARD_SIZE; column++)
            {
                if (board.getCell(row, column) == player && hasFive(board, row, column, player))
                {
                    return true;
                }
            }
        }

        return false;
    }

    static void foundFiveStones(const Board &board, CellPlayer player, std::vector<std::pair<int, int>> &foundFiveStones)
    {
        for (int row = 0; row < BOARD_SIZE; row++)
        {
            for (int column = 0; column < BOARD_SIZE; column++)
            {
                if (board.getCell(row, column) == player &&
                    hasFive(board, row, column, player))
                {
                    foundFiveStones.push_back(std::make_pair(row, column));
                }
            }
        }
    }

    // static bool canBreakFive(
    //     const Board &board,
    //     int row,
    //     int column,
    //     CellPlayer player,
    //     CellPlayer opponent)
    // {
    //     if (!hasFive(board, row, column, player))
    //         return false;

    //     if (player == CellPlayer::Empty ||
    //         opponent == CellPlayer::Empty ||
    //         player == opponent)
    //     {
    //         return false;
    //     }

    //     for (int candidateRow = 0; candidateRow < BOARD_SIZE; candidateRow++)
    //     {
    //         for (int candidateColumn = 0; candidateColumn < BOARD_SIZE; candidateColumn++)
    //         {
    //             if (!board.isEmptyCell(candidateRow, candidateColumn))
    //             {
    //                 continue;
    //             }

    //             Board simulatedBoard = board;

    //             if (!simulatedBoard.placeStone(candidateRow, candidateColumn, opponent))
    //             {
    //                 continue;
    //             }

    //             int capturedPairs = applyCaptures(simulatedBoard, candidateRow, candidateColumn, opponent);

    //             // This position does not perform a capture.
    //             if (capturedPairs == 0)
    //                 continue;

    //             if (!hasAnyFive(simulatedBoard, player))
    //                 return true;
    //         }
    //     }

    //     return false;
    // }

    // static bool canBreakFive(
    //     const Board &board,
    //     int row,
    //     int column,
    //     CellPlayer player,
    //     CellPlayer opponent)
    // {
    //     if (!hasFive(board, row, column, player))
    //         return false;

    //     if (player == CellPlayer::Empty ||
    //         opponent == CellPlayer::Empty ||
    //         player == opponent)
    //     {
    //         return false;
    //     }

    //     /*
    //         Marks possible capture positions.
    //         This also automatically avoids duplicate candidates.
    //     */
    //     bool candidates[BOARD_SIZE][BOARD_SIZE] = {};

    //     const int axes[][2] = {
    //         {0, 1}, // Horizontal
    //         {1, 0}, // Vertical
    //         {1, 1}, // Main diagonal
    //         {1, -1} // Opposite diagonal
    //     };

    //     /*
    //         Find every stone belonging to an existing alignment
    //         of five or more.
    //     */
    //     for (int stoneRow = 0;
    //          stoneRow < BOARD_SIZE;
    //          stoneRow++)
    //     {
    //         for (int stoneColumn = 0;
    //              stoneColumn < BOARD_SIZE;
    //              stoneColumn++)
    //         {
    //             if (board.getCell(stoneRow, stoneColumn) != player)
    //                 continue;

    //             if (!hasFive(
    //                     board,
    //                     stoneRow,
    //                     stoneColumn,
    //                     player))
    //             {
    //                 continue;
    //             }

    //             /*
    //                 A capturing stone must be one or two positions
    //                 away from a captured winning stone.
    //             */
    //             for (const auto &axis : axes)
    //             {
    //                 for (int distance = -2;
    //                      distance <= 2;
    //                      distance++)
    //                 {
    //                     if (distance == 0)
    //                         continue;

    //                     int candidateRow =
    //                         stoneRow + distance * axis[0];

    //                     int candidateColumn =
    //                         stoneColumn + distance * axis[1];

    //                     if (!Board::isInside(
    //                             candidateRow,
    //                             candidateColumn))
    //                     {
    //                         continue;
    //                     }

    //                     if (board.isEmptyCell(
    //                             candidateRow,
    //                             candidateColumn))
    //                     {
    //                         candidates[candidateRow]
    //                                   [candidateColumn] = true;
    //                     }
    //                 }
    //             }
    //         }
    //     }

    //     /*
    //         Simulate only the candidate positions instead of every
    //         empty position on the board.
    //     */
    //     for (int candidateRow = 0;
    //          candidateRow < BOARD_SIZE;
    //          candidateRow++)
    //     {
    //         for (int candidateColumn = 0;
    //              candidateColumn < BOARD_SIZE;
    //              candidateColumn++)
    //         {
    //             if (!candidates[candidateRow][candidateColumn])
    //                 continue;

    //             Board simulatedBoard = board;

    //             if (!simulatedBoard.placeStone(
    //                     candidateRow,
    //                     candidateColumn,
    //                     opponent))
    //             {
    //                 continue;
    //             }

    //             int capturedPairs = applyCaptures(
    //                 simulatedBoard,
    //                 candidateRow,
    //                 candidateColumn,
    //                 opponent);

    //             if (capturedPairs == 0)
    //                 continue;

    //             /*
    //                 The capture is successful only if the original
    //                 player has no remaining alignment of five.
    //             */
    //             if (!hasAnyFive(simulatedBoard, player))
    //                 return true;
    //         }
    //     }

    //     return false;
    // }

    static bool canBreakFive(const Board &board, int row, int column, CellPlayer player, CellPlayer opponent)
    {
        if (!Rules::hasFive(board, row, column, player))
            return false;

        const int directions[][2] = {
            {0, 1},
            {1, 0},
            {1, 1},
            {1, -1}};

        std::vector<std::pair<int, int>> foundFiveStones;
        Rules::foundFiveStones(board, player, foundFiveStones);
        for (const auto &stone : foundFiveStones)
        {
            int stoneRow = stone.first;
            int stoneColumn = stone.second;

            for (const auto &direction : directions)
            {
                if (checkCaptureBreakFive(board, stoneRow, stoneColumn,
                                          direction[0], direction[1], player, opponent) ||
                    checkCaptureBreakFive(board, stoneRow, stoneColumn,
                                          -direction[0], -direction[1], player, opponent))
                {
                    return true;
                }
            }
        }
        return false;
    }

    static bool hasFive(const Board &board, int row, int column, CellPlayer player)
    {
        if (!Board::isInside(row, column) || board.getCell(row, column) != player)
            return false;

        const int directions[][2] = {
            {0, 1},
            {1, 0},
            {1, 1},
            {1, -1}};

        for (const auto &direction : directions)
        {
            int count = countDirection(board, row, column,
                                       direction[0], direction[1], player);
            count += countDirection(board, row - direction[0], column - direction[1],
                                    -direction[0], -direction[1], player);
            if (count >= 5)
                return true;
        }
        return false;
    }
    static int applyCaptures(Board &board, int row, int column, CellPlayer player)
    {
        if (!Board::isInside(row, column) || board.getCell(row, column) != player)
            return 0;

        CellPlayer opponent;
        int capturedPairs = 0;
        const int directions[][2] = {
            {0, 1},
            {0, -1},
            {1, 0},
            {-1, 0},
            {1, 1},
            {-1, -1},
            {1, -1},
            {-1, 1}};

        if (CellPlayer::Black == player)
            opponent = CellPlayer::White;
        else if (CellPlayer::White == player)
            opponent = CellPlayer::Black;
        else
            return 0;

        for (const auto &direction : directions)
        {
            bool captured = checkCapture(board, row + direction[0], column + direction[1],
                                         direction[0], direction[1], player, opponent);
            if (captured)
            {
                board.setCell(row + direction[0], column + direction[1], CellPlayer::Empty);
                board.setCell(row + direction[0] * 2, column + direction[1] * 2, CellPlayer::Empty);
                capturedPairs++;
            }
        }

        return capturedPairs;
    }

    static int countFreeThrees(
        const Board &board,
        int row,
        int column,
        CellPlayer player)
    {
        if (player == CellPlayer::Empty)
            return 0;

        if (!Board::isInside(row, column))
            return 0;

        if (!board.isEmptyCell(row, column))
            return 0;

        Board simulatedBoard = board;

        if (!simulatedBoard.placeStone(row, column, player))
            return 0;

        const int directions[][2] = {
            {0, 1}, // Horizontal
            {1, 0}, // Vertical
            {1, 1}, // Main diagonal
            {1, -1} // Opposite diagonal
        };

        int freeThreeCount = 0;

        for (const auto &direction : directions)
        {
            if (createsFreeThreeOnAxis(
                    simulatedBoard,
                    row,
                    column,
                    direction[0],
                    direction[1],
                    player))
            {
                freeThreeCount++;
            }
        }

        return freeThreeCount;
    }

    static bool createsDoubleFreeThree(
        const Board &board,
        int row,
        int column,
        CellPlayer player)
    {
        return countFreeThrees(board, row, column, player) >= 2;
    }
};

#endif // RULES_HPP