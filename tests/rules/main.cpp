#include <iostream>
#include "../include/Board.hpp"
#include "../include/Rules.hpp"
#include "../include/Game.hpp"
#include "../include/Evaluator.hpp"
#include "../include/Move.hpp"
#include "../include/MoveGenerator.hpp"
#include "../include/Minimax.hpp"
#include "../include/printBoard.hpp"
#include <cassert>
#include <vector>
#include <limits>
#include <algorithm>

const Move *findMove(
    const std::vector<Move> &moves,
    int row,
    int column)
{
    auto iterator = std::find_if(
        moves.begin(),
        moves.end(),
        [row, column](const Move &move)
        {
            return move.row == row &&
                   move.column == column;
        });

    if (iterator == moves.end())
        return nullptr;

    return &(*iterator);
}

void assertMovesAreOrdered(
    const std::vector<Move> &moves)
{
    for (std::size_t index = 1;
         index < moves.size();
         index++)
    {
        assert(
            static_cast<int>(moves[index - 1].order) <=
            static_cast<int>(moves[index].order));
    }
}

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

#include <set>
#include <utility>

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
        candidatePositions.insert({
            move.row,
            move.column
        });
    }

    for (const Move &move : ordered)
    {
        orderedPositions.insert({
            move.row,
            move.column
        });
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

    assert(game.playMove(9, 9)); // Black
    assert(game.playMove(9, 10)); // White
    assert(game.playMove(10, 9)); // Black
    assert(game.playMove(8, 9)); // White

    assertSameCandidateMoves(game);
}

int main()
{
    testImmediateWin();
    testForcedBlock();
    testCapture();
    testNearbyMove();
    testOpenFour();
    testSameCandidateMoves();

    std::cout << "All ordering tests passed\n";
}

// Game game;

//     game.playMove(9, 4); // Black blocks the left side
//     game.playMove(9, 5); // White

//     game.playMove(0, 0); // Black filler
//     game.playMove(9, 6); // White

//     game.playMove(0, 2); // Black filler
//     game.playMove(9, 7); // White

//     game.playMove(1, 0); // Black filler
//     game.playMove(9, 8); // White

//     std::size_t normalNodes = 0;
//     std::size_t alphaBetaNodes = 0;
//     std::size_t alphaBetaOrderNodes = 0;
//     Move normalMove{-1, -1};
//     Move alphaBetaMove{-1, -1};
//     Move alphaBetaOrderMove{-1, -1};

//     int alphaBetaScore = Minimax::minimaxAlphaBeta(
//         game,
//         3,
//         std::numeric_limits<int>::min(),
//         std::numeric_limits<int>::max(),
//         CellPlayer::Black,
//         &alphaBetaMove,
//         alphaBetaNodes);

//     int alphaBetaOrderScore = Minimax::minimaxAlphaBetaOrder(
//         game,
//         3,
//         std::numeric_limits<int>::min(),
//         std::numeric_limits<int>::max(),
//         CellPlayer::Black,
//         &alphaBetaOrderMove,
//         alphaBetaOrderNodes);

//     int normalScore = Minimax::minimax(
//         game,
//         3,
//         CellPlayer::Black,
//         &normalMove,
//         normalNodes);

//     std::cout << "Nodes visited: "
//               << normalNodes << " vs " << alphaBetaNodes << " vs " << alphaBetaOrderNodes << '\n';
//     std::cout << "Normal score: " << normalScore << '\n';
//     std::cout << "Alpha-beta score: " << alphaBetaScore << '\n';
//     std::cout << "Alpha-beta order score: " << alphaBetaOrderScore << '\n';

//     std::cout << "Normal move: "
//               << normalMove.row << ", "
//               << normalMove.column << '\n';

//     std::cout << "Alpha-beta move: "
//               << alphaBetaMove.row << ", "
//               << alphaBetaMove.column << '\n';

//     std::cout << "Alpha-beta order move: "
//               << alphaBetaOrderMove.row << ", "
//               << alphaBetaOrderMove.column << '\n';

//     std::cout << "Nodes: "
//               << normalNodes << " vs "
//               << alphaBetaNodes << " vs "
//               << alphaBetaOrderNodes << '\n';

//     assert(normalScore == alphaBetaScore);

//     assert(normalMove.row == alphaBetaOrderMove.row);
//     assert(normalMove.column == alphaBetaOrderMove.column);

//     assert(normalMove.row == 9 && normalMove.column == 9);
//     assert(alphaBetaMove.row == 9 && alphaBetaMove.column == 9);
//     assert(alphaBetaOrderMove.row == 9 &&
//            alphaBetaOrderMove.column == 9);
//     printBoard(game.getBoard());