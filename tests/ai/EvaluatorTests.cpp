#include <iostream>
#include "../../engine/include/Board.hpp"
#include "../../engine/include/Rules.hpp"
#include "../../engine/include/Game.hpp"
#include "../../engine/include/Evaluator.hpp"
#include "../../engine/include/Move.hpp"
#include "../../engine/include/MoveGenerator.hpp"
#include "../../engine/include/Minimax.hpp"
#include "../../engine/include/printBoard.hpp"
#include "TestHelpers.hpp"
#include <cassert>
#include <vector>
#include <limits>
#include <algorithm>
#include <cstddef>

void testBrokenFours()
{
    Board first =
        createHorizontalPattern("X.XXX", CellPlayer::Black);

    Board second =
        createHorizontalPattern("XX.XX", CellPlayer::Black);

    Board third =
        createHorizontalPattern("XXX.X", CellPlayer::Black);

    Board contiguousLeft =
        createHorizontalPattern(".XXXX", CellPlayer::Black);

    Board contiguousRight =
        createHorizontalPattern("XXXX.", CellPlayer::Black);

    assert(Evaluator::evaluateBrokenFours(
               first, CellPlayer::Black) == 30000);

    assert(Evaluator::evaluateBrokenFours(
               second, CellPlayer::Black) == 30000);

    assert(Evaluator::evaluateBrokenFours(
               third, CellPlayer::Black) == 30000);

    // These belong to the contiguous evaluator.
    assert(Evaluator::evaluateBrokenFours(
               contiguousLeft, CellPlayer::Black) == 0);

    assert(Evaluator::evaluateBrokenFours(
               contiguousRight, CellPlayer::Black) == 0);
}

void testBrokenThrees()
{
    Board first =
        createHorizontalPattern(".XX.X.", CellPlayer::Black);

    Board second =
        createHorizontalPattern(".X.XX.", CellPlayer::Black);

    Board invalid =
        createHorizontalPattern(".X.X.X.", CellPlayer::Black);

    assert(Evaluator::evaluateBrokenThrees(
               first, CellPlayer::Black) == 3000);

    assert(Evaluator::evaluateBrokenThrees(
               second, CellPlayer::Black) == 3000);

    assert(Evaluator::evaluateBrokenThrees(
               invalid, CellPlayer::Black) == 0);
}

void testCaptureThreatEvaluation()
{
    Game game;

    assert(game.playMove(9, 8)); // Black anchor
    assert(game.playMove(9, 6)); // White
    assert(game.playMove(0, 0)); // Black filler
    assert(game.playMove(9, 7)); // White

    // Black captures at (9,5).
    assert(Evaluator::evaluateCaptureThreats(
               game,
               CellPlayer::Black) == 1000);
}

void testSingleCaptureThreat()
{
    Game game;
    assert(game.playMove(9, 8));
    assert(game.playMove(9, 6));
    assert(game.playMove(0, 0));
    assert(game.playMove(9, 7));

    int score = Evaluator::evaluateCaptureThreats(
        game,
        CellPlayer::Black);

    assert(score == 1000);
}

void runEvaluatorTests()
{
    testBrokenFours();
    testBrokenThrees();
    testCaptureThreatEvaluation();
    testSingleCaptureThreat();
}