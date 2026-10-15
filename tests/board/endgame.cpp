#include "../../engine/include/Game.hpp"
#include <cassert>
#include <iostream>

static Board five(int length = 5)
{
    Board board;
    for (int column = 5; column < 5 + length; ++column)
        board.setCell(9, column, CellPlayer::Black);
    return board;
}

static void testCaptureReplies()
{
    Board board = five();
    assert(!Rules::canBreakFive(board, 9, 9, CellPlayer::Black, CellPlayer::White));
    board.setCell(10, 7, CellPlayer::Black);
    board.setCell(11, 7, CellPlayer::White);
    assert(Rules::canBreakFive(board, 9, 9, CellPlayer::Black, CellPlayer::White));
    assert(board.getCell(9, 7) == CellPlayer::Black);
    assert(board.isEmptyCell(8, 7)); // Simulation leaves the input unchanged.

    for (int column = 5; column < 10; ++column)
        board.setCell(3, column, CellPlayer::Black);
    assert(!Rules::canBreakFive(board, 9, 9, CellPlayer::Black, CellPlayer::White));

    // Capturing the end of an overline still leaves five stones.
    board = five(6);
    board.setCell(10, 5, CellPlayer::Black);
    board.setCell(11, 5, CellPlayer::White);
    assert(!Rules::canBreakFive(board, 9, 9, CellPlayer::Black, CellPlayer::White));
}

static void testCaptureVictoryAwayFromFive()
{
    Board board = five();
    board.setCell(2, 1, CellPlayer::Black);
    board.setCell(2, 2, CellPlayer::Black);
    board.setCell(2, 3, CellPlayer::White);
    assert(!Rules::canBreakFive(board, 9, 9, CellPlayer::Black, CellPlayer::White, 6));
    assert(Rules::canBreakFive(board, 9, 9, CellPlayer::Black, CellPlayer::White, 8));
    // A single reply may capture multiple pairs to reach ten.
    board.setCell(3, 0, CellPlayer::Black);
    board.setCell(4, 0, CellPlayer::Black);
    board.setCell(5, 0, CellPlayer::White);
    assert(Rules::canBreakFive(board, 9, 9, CellPlayer::Black, CellPlayer::White, 6));
}

static Game pendingFive()
{
    Game game;
    for (int row : {0, 2, 4, 6})
    {
        assert(game.playMove(row, 1));
        assert(game.playMove(row, 3));
        assert(game.playMove(row, 2));
        assert(game.playMove(row, 0));
    }
    assert(game.getWhiteCapturedStones() == 8);
    // Set up a fifth capture away from the eventual alignment.
    assert(game.playMove(16, 1));
    assert(game.playMove(16, 3));
    assert(game.playMove(16, 2));
    assert(game.playMove(18, 18));
    for (int column = 5; column < 10; ++column)
    {
        assert(game.playMove(12, column));
        if (column < 9)
            assert(game.playMove(18, (column - 5) * 2));
    }
    assert(game.getGameStatus() == GameStatus::Playing);
    assert(game.getCurrentPlayerCell() == CellPlayer::White);
    return game;
}

static void testGameResolution()
{
    Game game = pendingFive();
    assert(game.playMove(16, 0));
    assert(game.getWhiteCapturedStones() == 10);
    assert(game.getWinnerCell() == CellPlayer::White);
    assert(Rules::hasAnyFive(game.getBoard(), CellPlayer::Black));

    game = pendingFive();
    assert(game.playMove(18, 10)); // Declining the capture loses immediately.
    assert(game.getWinnerCell() == CellPlayer::Black);
}

static void testBreakingAlignmentContinuesGame()
{
    Game game;
    const int moves[][2] = {
        {9, 5}, {11, 7}, {10, 7}, {0, 0}, {9, 6}, {0, 2},
        {9, 7}, {2, 0}, {9, 8}, {2, 2}, {9, 9}};
    for (const auto &move : moves)
        assert(game.playMove(move[0], move[1]));
    assert(game.getGameStatus() == GameStatus::Playing);
    assert(game.playMove(8, 7));
    assert(game.getGameStatus() == GameStatus::Playing);
    assert(game.getWhiteCapturedStones() == 2);
    assert(!Rules::hasAnyFive(game.getBoard(), CellPlayer::Black));
}

int main()
{
    testCaptureReplies();
    testCaptureVictoryAwayFromFive();
    testGameResolution();
    testBreakingAlignmentContinuesGame();
    std::cout << "Endgame tests passed\n";
}
