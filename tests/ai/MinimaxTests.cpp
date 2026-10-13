#include "../../engine/include/Board.hpp"
#include "../../engine/include/Game.hpp"
#include "../../engine/include/Minimax.hpp"
#include "../../engine/include/Move.hpp"

#include <cassert>
#include <cstddef>
#include <iostream>
#include <limits>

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

        Minimax::minimaxAlphaBetaOrder(
            game,
            1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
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

        int score = Minimax::minimaxAlphaBetaOrder(
            game,
            1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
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

        int orderedScore =
            Minimax::minimaxAlphaBetaOrder(
                game,
                depth,
                std::numeric_limits<int>::min(),
                std::numeric_limits<int>::max(),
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

        int score = Minimax::minimaxAlphaBetaOrder(
            game,
            1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            CellPlayer::White,
            &move,
            nodes);

        assert(score == 1000000);
        assert(move.row == 9);
        assert(move.column == 9);
    }
}

void runMinimaxTests()
{
    testCenterOpening();
    testImmediateWin();
    testForcedBlockAndAlgorithmsAgree();
    testWhiteImmediateWin();

    std::cout << "Minimax tests passed\n";
}