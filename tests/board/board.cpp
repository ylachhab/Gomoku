#include <cassert>
#include "../../engine/include/Board.hpp"
#include "../../engine/include/Rules.hpp"

static void testStraightFreeThree()
{
    Board board;

    board.setCell(9, 8, CellPlayer::Black);
    board.setCell(9, 10, CellPlayer::Black);

    // Proposed move at (9,9):
    // . B B B .
    assert(Rules::countFreeThrees(
               board, 9, 9, CellPlayer::Black) == 1);
}

static void testBrokenFreeThree()
{
    Board board;

    board.setCell(9, 8, CellPlayer::Black);
    board.setCell(9, 11, CellPlayer::Black);

    // Proposed move:
    // . B B . B .
    //
    // The gap can be filled to produce:
    // . B B B B .
    assert(Rules::countFreeThrees(
               board, 9, 9, CellPlayer::Black) == 1);
}

static void testSeparatedStonesAreNotFreeThree()
{
    Board board;

    board.setCell(9, 7, CellPlayer::Black);
    board.setCell(9, 11, CellPlayer::Black);

    // After proposed move:
    // B . B . B
    //
    // One extra move cannot produce .BBBB.
    assert(Rules::countFreeThrees(
               board, 9, 9, CellPlayer::Black) == 0);
}

static void testBlockedThree()
{
    Board board;

    board.setCell(9, 7, CellPlayer::White);
    board.setCell(9, 8, CellPlayer::Black);
    board.setCell(9, 10, CellPlayer::Black);

    // W B B B .
    // The left end is blocked.
    assert(Rules::countFreeThrees(
               board, 9, 9, CellPlayer::Black) == 0);
}

static void testBoardEdgeIsNotOpen()
{
    Board board;

    board.setCell(0, 1, CellPlayer::Black);
    board.setCell(0, 2, CellPlayer::Black);

    // Proposed move at (0,0) cannot have two open ends.
    assert(Rules::countFreeThrees(
               board, 0, 0, CellPlayer::Black) == 0);
}

static void testHorizontalVerticalDoubleThree()
{
    Board board;

    board.setCell(9, 8, CellPlayer::Black);
    board.setCell(9, 10, CellPlayer::Black);

    board.setCell(8, 9, CellPlayer::Black);
    board.setCell(10, 9, CellPlayer::Black);

    assert(Rules::countFreeThrees(
               board, 9, 9, CellPlayer::Black) == 2);

    assert(Rules::createsDoubleFreeThree(
        board, 9, 9, CellPlayer::Black));
}

static void testHorizontalDiagonalDoubleThree()
{
    Board board;

    // Horizontal
    board.setCell(9, 8, CellPlayer::Black);
    board.setCell(9, 10, CellPlayer::Black);

    // Main diagonal
    board.setCell(8, 8, CellPlayer::Black);
    board.setCell(10, 10, CellPlayer::Black);

    assert(Rules::countFreeThrees(
               board, 9, 9, CellPlayer::Black) == 2);
}

int main()
{
    testStraightFreeThree();
    testBrokenFreeThree();
    testSeparatedStonesAreNotFreeThree();
    testBlockedThree();
    testBoardEdgeIsNotOpen();
    testHorizontalVerticalDoubleThree();
    testHorizontalDiagonalDoubleThree();

    return 0;
}