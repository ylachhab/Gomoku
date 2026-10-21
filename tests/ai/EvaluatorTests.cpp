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
#include "Evaluator_reference.hpp"
#include <cassert>
#include <vector>
#include <limits>
#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <numeric>
#include <random>
#include <utility>

namespace
{
    void assertPatternScoresMatchReference(const Board &board)
    {
        for (CellPlayer player : {CellPlayer::Black, CellPlayer::White})
        {
            assert(Evaluator::evaluatePatterns(board, player) ==
                   EvaluatorReference::evaluatePatterns(board, player));
            assert(Evaluator::evaluateBrokenFours(board, player) ==
                   EvaluatorReference::evaluateBrokenFours(board, player));
            assert(Evaluator::evaluateBrokenThrees(board, player) ==
                   EvaluatorReference::evaluateBrokenThrees(board, player));
            assert(Evaluator::evaluateBrokenPatterns(board, player) ==
                   EvaluatorReference::evaluateBrokenPatterns(board, player));
        }
    }

    void assertGameScoresMatchReference(const Game &game)
    {
        assertPatternScoresMatchReference(game.getBoard());
        for (CellPlayer player : {CellPlayer::Black, CellPlayer::White})
        {
            assert(Evaluator::evaluateCaptureThreats(game, player) ==
                   EvaluatorReference::evaluateCaptureThreats(game, player));
            assert(Evaluator::evaluate(game, player) ==
                   EvaluatorReference::evaluate(game, player));
        }
    }

    Game compareReplay(std::initializer_list<std::pair<int, int>> moves)
    {
        Game game;
        assertGameScoresMatchReference(game);
        for (const auto &move : moves)
        {
            assert(game.playMove(move.first, move.second));
            assertGameScoresMatchReference(game);
        }
        return game;
    }

    void testReferencePatternsInAllDirections()
    {
        const int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        for (CellPlayer player : {CellPlayer::Black, CellPlayer::White})
            for (const auto &direction : directions)
                for (const std::string &pattern : {
                         std::string(".XX."), std::string(".XXX."),
                         std::string(".XXXX."), std::string("XXXXX"),
                         std::string("XXXXXX"), std::string("X.XXX"),
                         std::string("XX.XX"), std::string("XXX.X"),
                         std::string(".XX.X."), std::string(".X.XX."),
                         std::string("OXXX."), std::string(".X.X.X.")})
                    for (int startRow : {0, 6, 12, 18})
                        for (int startColumn : {0, 6, 12, 18})
                        {
                            const int last = static_cast<int>(pattern.size()) - 1;
                            if (!Board::isInside(startRow + last * direction[0],
                                                 startColumn + last * direction[1]))
                                continue;
                            Board board;
                            for (std::size_t index = 0; index < pattern.size(); ++index)
                            {
                                const int row = startRow + static_cast<int>(index) * direction[0];
                                const int column = startColumn + static_cast<int>(index) * direction[1];
                                if (pattern[index] != '.')
                                    board.setCell(row, column, pattern[index] == 'X' ? player :
                                        (player == CellPlayer::Black ? CellPlayer::White : CellPlayer::Black));
                            }
                            assertPatternScoresMatchReference(board);
                        }

        // Filling this broken-three gap creates free threes on two other axes.
        Board crossing;
        for (const auto &stone : {std::pair<int, int>{9, 7}, {9, 8},
                                  {9, 10}, {8, 9}, {10, 9}, {8, 8}, {10, 10}})
            crossing.setCell(stone.first, stone.second, CellPlayer::Black);
        assert(!Game::isLegalMove(crossing, 9, 9, CellPlayer::Black));
        assertPatternScoresMatchReference(crossing);
    }

    void testBothColorsOnSameLine()
    {
        const int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        for (const auto &direction : directions)
            for (const std::string &pattern : {
                     std::string(".BB.B.WW.W."), std::string("B.BBBW.WWW"),
                     std::string("B.WBB"), std::string(".BW.B."),
                     std::string(".BBB.WWWW.")})
            {
                Board board;
                const int startColumn = direction[1] < 0 ? 14 : 4;
                for (std::size_t index = 0; index < pattern.size(); ++index)
                    if (pattern[index] != '.')
                        board.setCell(4 + static_cast<int>(index) * direction[0],
                                      startColumn + static_cast<int>(index) * direction[1],
                                      pattern[index] == 'B' ? CellPlayer::Black : CellPlayer::White);
                assertPatternScoresMatchReference(board);
                for (CellPlayer player : {CellPlayer::Black, CellPlayer::White})
                {
                    if (pattern == ".BB.B.WW.W.")
                        assert(Evaluator::evaluateBrokenThrees(board, player) == 3000);
                    if (pattern == "B.BBBW.WWW")
                        assert(Evaluator::evaluateBrokenFours(board, player) == 30000);
                    if (pattern == "B.WBB")
                        assert(Evaluator::evaluateBrokenFours(board, player) == 0);
                }
            }
    }

    void testSharedGapLegality()
    {
        Board board;
        // Two Black broken fours share (9,9); White has a third on a diagonal.
        for (int offset : {-2, -1, 1, 2})
        {
            board.setCell(9, 9 + offset, CellPlayer::Black);
            board.setCell(9 + offset, 9, CellPlayer::Black);
            board.setCell(9 + offset, 9 + offset, CellPlayer::White);
        }
        assertPatternScoresMatchReference(board);
        assert(Evaluator::evaluateBrokenFours(board, CellPlayer::Black) == 60000);
        assert(Evaluator::evaluateBrokenFours(board, CellPlayer::White) == 30000);

        // Reusing the same board object must not reuse an earlier cached answer.
        board.setCell(9, 9, CellPlayer::White);
        assertPatternScoresMatchReference(board);
        assert(Evaluator::evaluateBrokenFours(board, CellPlayer::Black) == 0);
        board.setCell(9, 9, CellPlayer::Empty);
        assert(Evaluator::evaluateBrokenFours(board, CellPlayer::Black) == 60000);

        // The same square can be illegal for Black and legal for White.
        Board differentColors;
        for (const auto &stone : {std::pair<int, int>{9, 7}, {9, 8}, {9, 10},
                                  {8, 9}, {10, 9}, {8, 8}, {10, 10}})
            differentColors.setCell(stone.first, stone.second, CellPlayer::Black);
        for (int offset : {-2, -1, 1, 2})
            differentColors.setCell(9 + offset, 9 - offset, CellPlayer::White);
        assert(!Game::isLegalMove(differentColors, 9, 9, CellPlayer::Black));
        assert(Game::isLegalMove(differentColors, 9, 9, CellPlayer::White));
        assertPatternScoresMatchReference(differentColors);
        assert(Evaluator::evaluateBrokenFours(differentColors, CellPlayer::White) == 30000);

        // Two Black broken fours share an illegal gap: the other two axes
        // would each introduce a free three. Both matching patterns must reject the gap.
        Board illegal;
        for (int offset : {-2, -1, 1, 2})
        {
            illegal.setCell(9, 9 + offset, CellPlayer::Black);
            illegal.setCell(9 + offset, 9, CellPlayer::Black);
        }
        for (int offset : {-1, 1})
        {
            illegal.setCell(9 + offset, 9 + offset, CellPlayer::Black);
            illegal.setCell(9 + offset, 9 - offset, CellPlayer::Black);
        }
        assert(!Game::isLegalMove(illegal, 9, 9, CellPlayer::Black));
        assertPatternScoresMatchReference(illegal);
        assert(Evaluator::evaluateBrokenFours(illegal, CellPlayer::Black) == 0);
    }

    void testReferenceGameSequences()
    {
        // Threat and capture, including both capture counts and changed lines.
        Game capture = compareReplay({{9, 8}, {9, 6}, {0, 0}, {9, 7}, {9, 5}});
        assert(capture.getBlackCapturedStones() == 2);

        // One move captures two pairs along different axes.
        Game multiple = compareReplay({{9, 12}, {9, 10}, {12, 9}, {9, 11},
                                        {0, 0}, {10, 9}, {0, 2}, {11, 9}, {9, 9}});
        assert(multiple.getBlackCapturedStones() == 4);

        // A capture remains legal even when the placed stone creates two threes.
        Game captureThree = compareReplay({{9, 8}, {10, 10}, {9, 10}, {11, 11},
                                            {8, 9}, {0, 0}, {10, 9}, {0, 2},
                                            {12, 12}, {0, 4}});
        assert(Rules::createsDoubleFreeThree(
            captureThree.getBoard(), 9, 9, CellPlayer::Black));
        assert(Game::isLegalMove(captureThree.getBoard(), 9, 9, CellPlayer::Black));
        assert(Evaluator::evaluateCaptureThreats(captureThree, CellPlayer::Black) >= 1000);
        assert(captureThree.playMove(9, 9));
        assert(captureThree.getBlackCapturedStones() == 2);
        assertGameScoresMatchReference(captureThree);

        Game blackWin = compareReplay({{9, 5}, {0, 0}, {9, 6}, {0, 2},
                                        {9, 7}, {1, 0}, {9, 8}, {1, 2}, {9, 9}});
        assert(blackWin.getWinnerCell() == CellPlayer::Black);
        Game whiteWin = compareReplay({{0, 0}, {9, 5}, {0, 2}, {9, 6},
                                        {1, 0}, {9, 7}, {1, 2}, {9, 8}, {2, 0}, {9, 9}});
        assert(whiteWin.getWinnerCell() == CellPlayer::White);

        Game pending = compareReplay({{9, 5}, {11, 7}, {10, 7}, {0, 0},
                                       {9, 6}, {0, 2}, {9, 7}, {2, 0},
                                       {9, 8}, {2, 2}, {9, 9}});
        assert(pending.getGameStatus() == GameStatus::Playing);
        assert(Rules::hasAnyFive(pending.getBoard(), CellPlayer::Black));
        Game broken = pending;
        assert(broken.playMove(8, 7));
        assertGameScoresMatchReference(broken);
        assert(!Rules::hasAnyFive(broken.getBoard(), CellPlayer::Black));
        assert(pending.playMove(18, 18));
        assert(pending.getWinnerCell() == CellPlayer::Black);
        assertGameScoresMatchReference(pending);

        Game captureWin;
        for (int row : {0, 2, 4, 6, 8})
            for (int column : {1, 3, 2, 0})
            {
                assert(captureWin.playMove(row, column));
                assertGameScoresMatchReference(captureWin);
            }
        assert(captureWin.getWhiteCapturedStones() == 10);
        assert(captureWin.getWinnerCell() == CellPlayer::White);
    }

    void testReferenceOnDeterministicLegalGames()
    {
        std::mt19937 random(42);
        std::vector<int> squares(BOARD_AREA);
        std::iota(squares.begin(), squares.end(), 0);
        for (int sample = 0; sample < 4; ++sample)
        {
            Game game;
            for (int ply = 0; ply < 40 && game.getGameStatus() == GameStatus::Playing; ++ply)
            {
                std::shuffle(squares.begin(), squares.end(), random);
                bool played = false;
                for (int square : squares)
                    if (game.playMove(square / BOARD_SIZE, square % BOARD_SIZE))
                    {
                        played = true;
                        break;
                    }
                assert(played);
                assertGameScoresMatchReference(game);
            }
        }
    }
}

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
    testReferencePatternsInAllDirections();
    testBothColorsOnSameLine();
    testSharedGapLegality();
    testReferenceGameSequences();
    testReferenceOnDeterministicLegalGames();
}
