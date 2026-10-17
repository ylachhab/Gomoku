#include "../../engine/include/Board.hpp"
#include "../../engine/include/Game.hpp"
#include "../../engine/include/Minimax.hpp"
#include "../../engine/include/Move.hpp"
#include "../../engine/include/Evaluator.hpp"

#include <cassert>
#include <cstddef>
#include <iostream>
#include <limits>
#include <chrono>

int runOrderedSearch(
    const Game &game,
    int depth,
    CellPlayer aiPlayer,
    Move *selectedMove,
    std::size_t &nodesVisited)
{
    const auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::seconds(30);

    bool timedOut = false;

    int score = Minimax::minimaxAlphaBetaOrder(
        game,
        depth,
        std::numeric_limits<int>::min(),
        std::numeric_limits<int>::max(),
        aiPlayer,
        selectedMove,
        nodesVisited,
        deadline,
        timedOut);

    assert(!timedOut);

    return score;
}

namespace
{
    void assertGamesEqual(
        const Game &first,
        const Game &second)
    {
        assert(
            first.getCurrentPlayerCell() ==
            second.getCurrentPlayerCell());

        assert(
            first.getGameStatus() ==
            second.getGameStatus());

        assert(
            first.getWinnerCell() ==
            second.getWinnerCell());

        assert(
            first.getBlackCapturedStones() ==
            second.getBlackCapturedStones());

        assert(
            first.getWhiteCapturedStones() ==
            second.getWhiteCapturedStones());

        for (int row = 0; row < BOARD_SIZE; row++)
        {
            for (int column = 0;
                 column < BOARD_SIZE;
                 column++)
            {
                assert(
                    first.getBoard().getCell(row, column) ==
                    second.getBoard().getCell(row, column));
            }
        }
    }

    void testCenterOpening()
    {
        Game game;
        Move move{-1, -1, CellOrder::Empty};
        std::size_t nodes = 0;

        runOrderedSearch(
            game,
            1,
            CellPlayer::Black,
            &move,
            nodes);

        assert(move.row == BOARD_SIZE / 2);
        assert(move.column == BOARD_SIZE / 2);
        assert(nodes > 0);
    }

    void testImmediateWin()
    {
        Game game;

        assert(game.playMove(9, 5)); // Black
        assert(game.playMove(0, 0)); // White
        assert(game.playMove(9, 6)); // Black
        assert(game.playMove(0, 2)); // White
        assert(game.playMove(9, 7)); // Black
        assert(game.playMove(1, 0)); // White
        assert(game.playMove(9, 8)); // Black
        assert(game.playMove(1, 2)); // White

        Move move{-1, -1, CellOrder::Empty};
        std::size_t nodes = 0;

        int score = runOrderedSearch(
            game,
            1,
            CellPlayer::Black,
            &move,
            nodes);

        assert(score == 1000000);
        assert(move.row == 9);
        assert(move.column == 4 ||
               move.column == 9);
    }

    void testForcedBlockAndAlgorithmsAgree()
    {
        Game game;

        assert(game.playMove(9, 4)); // Black
        assert(game.playMove(9, 5)); // White
        assert(game.playMove(0, 0)); // Black
        assert(game.playMove(9, 6)); // White
        assert(game.playMove(0, 2)); // Black
        assert(game.playMove(9, 7)); // White
        assert(game.playMove(1, 0)); // Black
        assert(game.playMove(9, 8)); // White

        Game original = game;

        std::size_t normalNodes = 0;
        std::size_t alphaBetaNodes = 0;
        std::size_t orderedNodes = 0;

        Move normalMove{-1, -1, CellOrder::Empty};
        Move alphaBetaMove{-1, -1, CellOrder::Empty};
        Move orderedMove{-1, -1, CellOrder::Empty};

        constexpr int depth = 2;

        int normalScore = Minimax::minimax(
            game,
            depth,
            CellPlayer::Black,
            &normalMove,
            normalNodes);

        int alphaBetaScore =
            Minimax::minimaxAlphaBeta(
                game,
                depth,
                std::numeric_limits<int>::min(),
                std::numeric_limits<int>::max(),
                CellPlayer::Black,
                &alphaBetaMove,
                alphaBetaNodes);

        int orderedScore = runOrderedSearch(
            game,
            depth,
            CellPlayer::Black,
            &orderedMove,
            orderedNodes);

        assert(normalScore == alphaBetaScore);
        assert(normalScore == orderedScore);

        assert(normalMove.row == 9);
        assert(normalMove.column == 9);

        assert(alphaBetaMove.row == 9);
        assert(alphaBetaMove.column == 9);

        assert(orderedMove.row == 9);
        assert(orderedMove.column == 9);

        // Searching must not modify the real game.
        assertGamesEqual(game, original);

        std::cout
            << "Minimax nodes: " << normalNodes
            << ", alpha-beta: " << alphaBetaNodes
            << ", ordered: " << orderedNodes
            << '\n';
    }

    void testWhiteImmediateWin()
    {
        Game game;

        assert(game.playMove(0, 0)); // Black
        assert(game.playMove(9, 5)); // White
        assert(game.playMove(0, 2)); // Black
        assert(game.playMove(9, 6)); // White
        assert(game.playMove(1, 0)); // Black
        assert(game.playMove(9, 7)); // White
        assert(game.playMove(1, 2)); // Black
        assert(game.playMove(9, 8)); // White
        assert(game.playMove(9, 4)); // Black blocks left

        assert(
            game.getCurrentPlayerCell() ==
            CellPlayer::White);

        Move move{-1, -1, CellOrder::Empty};
        std::size_t nodes = 0;

        int score = runOrderedSearch(
            game,
            1,
            CellPlayer::White,
            &move,
            nodes);

        assert(score == 1000000);
        assert(move.row == 9);
        assert(move.column == 9);
    }
}

void testIterativeDeepeningCompletesDepthOne()
{
    Game game;

    SearchResult result =
        Minimax::iterativeDeepening(
            game,
            CellPlayer::Black,
            1,
            std::chrono::milliseconds(5000));

    assert(!result.timedOut);
    assert(result.completedDepth == 1);
    assert(result.nodesVisited > 0);
    // The fallback and root each generate moves; the single leaf is evaluated.
    assert(result.profile.moveGenerationCalls == 2);
    assert(result.profile.evaluationCalls == 1);
    assert(result.profile.moveGenerationMs >= 0);
    assert(result.profile.evaluationMs >= 0);
    assert(result.profile.totalMs >=
           result.profile.moveGenerationMs + result.profile.evaluationMs);

    assert(result.move.row == BOARD_SIZE / 2);
    assert(result.move.column == BOARD_SIZE / 2);

    assert(Game::isLegalMove(
        game.getBoard(),
        result.move.row,
        result.move.column,
        CellPlayer::Black));
}

void testIterativeDeepeningZeroTimeFallback()
{
    Game game;

    SearchResult result =
        Minimax::iterativeDeepening(
            game,
            CellPlayer::Black,
            10,
            std::chrono::milliseconds(0));

    assert(result.timedOut);
    assert(result.completedDepth == 0);

    // It must still return a legal fallback.
    assert(result.move.row >= 0);
    assert(result.move.column >= 0);

    assert(Game::isLegalMove(
        game.getBoard(),
        result.move.row,
        result.move.column,
        CellPlayer::Black));

    // Empty-board fallback should be the center.
    assert(result.move.row == BOARD_SIZE / 2);
    assert(result.move.column == BOARD_SIZE / 2);
}

void testIterativeDeepeningImmediateWin()
{
    Game game;

    assert(game.playMove(9, 5)); // Black
    assert(game.playMove(0, 0)); // White
    assert(game.playMove(9, 6)); // Black
    assert(game.playMove(0, 2)); // White
    assert(game.playMove(9, 7)); // Black
    assert(game.playMove(1, 0)); // White
    assert(game.playMove(9, 8)); // Black
    assert(game.playMove(1, 2)); // White

    SearchResult result =
        Minimax::iterativeDeepening(
            game,
            CellPlayer::Black,
            10,
            std::chrono::milliseconds(5000));

    assert(!result.timedOut);
    assert(result.completedDepth == 1);
    assert(result.score == Evaluator::WIN_SCORE);

    assert(result.move.row == 9);
    assert(
        result.move.column == 4 ||
        result.move.column == 9);

    Game verification = game;

    assert(verification.playMove(
        result.move.row,
        result.move.column));

    assert(
        verification.getWinnerCell() ==
        CellPlayer::Black);
}

void testIterativeDeepeningWrongTurn()
{
    Game game;

    // A new game starts with Black, but we ask White to move.
    SearchResult result =
        Minimax::iterativeDeepening(
            game,
            CellPlayer::White,
            3,
            std::chrono::milliseconds(1000));

    assert(result.move.row == -1);
    assert(result.move.column == -1);
    assert(result.completedDepth == 0);
    assert(result.nodesVisited == 0);
    assert(!result.timedOut);
}

void testIterativeDeepeningPreservesGame()
{
    Game game;

    assert(game.playMove(9, 9));  // Black
    assert(game.playMove(9, 10)); // White
    assert(game.playMove(10, 9)); // Black
    assert(game.playMove(8, 9));  // White

    Game original = game;

    SearchResult result =
        Minimax::iterativeDeepening(
            game,
            CellPlayer::Black,
            1,
            std::chrono::milliseconds(5000));

    assert(result.completedDepth == 1);
    assert(result.nodesVisited > 0);

    assertGamesEqual(game, original);
}

void runMinimaxTests()
{
    testCenterOpening();
    testImmediateWin();
    testForcedBlockAndAlgorithmsAgree();
    testWhiteImmediateWin();

    testIterativeDeepeningCompletesDepthOne();
    testIterativeDeepeningZeroTimeFallback();
    testIterativeDeepeningImmediateWin();
    testIterativeDeepeningWrongTurn();
    testIterativeDeepeningPreservesGame();

    std::cout << "Minimax tests passed\n";
}