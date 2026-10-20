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
#include <set>
#include <utility>

void testImmediateWin()
{
    Game game;

    game.playMove(9, 5); // Black
    game.playMove(0, 0); // White
    game.playMove(9, 6); // Black
    game.playMove(0, 2); // White
    game.playMove(9, 7); // Black
    game.playMove(1, 0); // White
    game.playMove(9, 8); // Black
    game.playMove(1, 2); // White

    std::vector<Move> moves =
        MoveGenerator::generateOrderMoves(game);

    const Move *left = findMove(moves, 9, 4);
    const Move *right = findMove(moves, 9, 9);

    assert(left != nullptr);
    assert(right != nullptr);

    assert(left->order == CellOrder::Win);
    assert(right->order == CellOrder::Win);

    assertMovesAreOrdered(moves);
}

void testForcedBlock()
{
    Game game;

    game.playMove(9, 4); // Black
    game.playMove(9, 5); // White
    game.playMove(0, 0); // Black
    game.playMove(9, 6); // White
    game.playMove(0, 2); // Black
    game.playMove(9, 7); // White
    game.playMove(1, 0); // Black
    game.playMove(9, 8); // White

    std::vector<Move> moves =
        MoveGenerator::generateOrderMoves(game);

    const Move *block = findMove(moves, 9, 9);

    assert(block != nullptr);
    assert(block->order == CellOrder::Block);

    assertMovesAreOrdered(moves);
}

void testCapture()
{
    Game game;

    game.playMove(9, 8); // Black anchor
    game.playMove(9, 6); // White
    game.playMove(0, 0); // Black filler
    game.playMove(9, 7); // White

    std::vector<Move> moves =
        MoveGenerator::generateOrderMoves(game);

    const Move *capture = findMove(moves, 9, 5);

    assert(capture != nullptr);
    assert(capture->order == CellOrder::Capture);

    assertMovesAreOrdered(moves);
}

void testNearbyMove()
{
    Game game;

    game.playMove(9, 9); // Black
    game.playMove(0, 0); // White

    std::vector<Move> moves =
        MoveGenerator::generateOrderMoves(game);

    const Move *nearby = findMove(moves, 7, 9);

    assert(nearby != nullptr);
    assert(nearby->order == CellOrder::Nearby);

    assertMovesAreOrdered(moves);
}

void testOpenFour()
{
    Game game;

    game.playMove(9, 5); // Black
    game.playMove(0, 0); // White
    game.playMove(9, 6); // Black
    game.playMove(0, 2); // White
    game.playMove(9, 8); // Black
    game.playMove(1, 0); // White

    std::vector<Move> moves =
        MoveGenerator::generateOrderMoves(game);

    const Move *openFour = findMove(moves, 9, 7);

    assert(openFour != nullptr);
    assert(openFour->order == CellOrder::OpenFour);

    assertMovesAreOrdered(moves);
}

void testStraightThree()
{
    Game game;

    assert(game.playMove(9, 5)); // Black
    assert(game.playMove(0, 0)); // White filler
    assert(game.playMove(9, 6)); // Black
    assert(game.playMove(0, 2)); // White filler

    // Playing at (9,7) creates .XXX. with both ends open.
    const std::vector<Move> moves = MoveGenerator::generateOrderMoves(game);
    const Move *three = findMove(moves, 9, 7);

    assert(three != nullptr);
    assert(three->order == CellOrder::Three);
    assertMovesAreOrdered(moves);
}

void testBrokenThree()
{
    Game game;

    assert(game.playMove(9, 5)); // Black
    assert(game.playMove(0, 0)); // White filler
    assert(game.playMove(9, 7)); // Black
    assert(game.playMove(0, 2)); // White filler

    // Playing at (9,8) creates .X.XX.; filling the gap makes an open four.
    const std::vector<Move> moves = MoveGenerator::generateOrderMoves(game);
    const Move *three = findMove(moves, 9, 8);

    assert(three != nullptr);
    assert(three->order == CellOrder::Three);
    assertMovesAreOrdered(moves);
}

void assertSameCandidateMoves(const Game &game)
{
    std::vector<Move> candidates =
        MoveGenerator::generateCandidateMoves(game);

    std::vector<Move> ordered =
        MoveGenerator::generateOrderMoves(game);

    std::set<std::pair<int, int>> candidatePositions;
    std::set<std::pair<int, int>> orderedPositions;

    for (const Move &move : candidates)
    {
        candidatePositions.insert({move.row,
                                   move.column});
    }

    for (const Move &move : ordered)
    {
        orderedPositions.insert({move.row,
                                 move.column});
    }

    // Check for duplicate moves.
    assert(candidatePositions.size() == candidates.size());
    assert(orderedPositions.size() == ordered.size());

    // Check that both generators return identical coordinates.
    assert(candidatePositions == orderedPositions);
}

void testSameCandidateMoves()
{
    Game game;

    assert(game.playMove(9, 9));  // Black
    assert(game.playMove(9, 10)); // White
    assert(game.playMove(10, 9)); // Black
    assert(game.playMove(8, 9));  // White

    assertSameCandidateMoves(game);
}

void runMoveGeneratorTests()
{
    testImmediateWin();
    testForcedBlock();
    testCapture();
    testNearbyMove();
    testOpenFour();
    testStraightThree();
    testBrokenThree();
    testSameCandidateMoves();
}
