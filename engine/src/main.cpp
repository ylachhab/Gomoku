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

int main()
{
    // Game game;

    // Move bestMove{-1, -1};

    // if (game.getBoard().isBoardEmpty())
    // {
    //     bestMove = {
    //         BOARD_SIZE / 2,
    //         BOARD_SIZE / 2};
    // }
    // else
    // {
    //     int score = Minimax::minimax(
    //         game,
    //         1,
    //         CellPlayer::Black,
    //         &bestMove);
    //     std::cout << "Score: " << score << '\n';
    // }
    // std::cout << "Best move: "
    //           << bestMove.row << ", "
    //           << bestMove.column << '\n';

    // Game game;

    // game.playMove(9, 5); // Black
    // game.playMove(0, 0); // White
    // game.playMove(9, 6); // Black
    // game.playMove(0, 2); // White
    // game.playMove(9, 7); // Black
    // game.playMove(1, 0); // White
    // game.playMove(9, 8); // Black
    // game.playMove(1, 2); // White

    // Move bestMove{-1, -1};

    // int score = Minimax::minimax(
    //     game,
    //     1,
    //     CellPlayer::Black,
    //     &bestMove);

    // std::cout << "Score: " << score << '\n';
    // std::cout << "Move: "
    //           << bestMove.row << ", "
    //           << bestMove.column << '\n';

    // std::vector<Move> moves = MoveGenerator::generateCandidateMoves(game);
    // for (const auto &move : moves)
    // {
    //     std::cout << "Candidate Move: "
    //               << move.row << ", "
    //               << move.column << '\n';
    // }

    // assert(bestMove.row == 9);
    // assert(bestMove.column == 4 ||
    //        bestMove.column == 9);

    Game game;

    game.playMove(9, 4); // Black blocks the left side
    game.playMove(9, 5); // White

    game.playMove(0, 0); // Black filler
    game.playMove(9, 6); // White

    game.playMove(0, 2); // Black filler
    game.playMove(9, 7); // White

    game.playMove(1, 0); // Black filler
    game.playMove(9, 8); // White

    // Position:
    // B W W W W .
    //         Black must play at (9,9)

    // Move bestMove{-1, -1};

    // int score = Minimax::minimax(
    //     game,
    //     3,
    //     CellPlayer::Black,
    //     &bestMove);

    // std::cerr << "Score: " << score << '\n';
    // std::cerr << "Best move: "
    //           << bestMove.row << ", "
    //           << bestMove.column << '\n';

    // assert(bestMove.row == 9);
    // assert(bestMove.column == 9);

    std::size_t normalNodes = 0;
    std::size_t alphaBetaNodes = 0;
    Move normalMove{-1, -1};
    Move alphaBetaMove{-1, -1};

    int alphaBetaScore = Minimax::minimaxAlphaBeta(
        game,
        3,
        std::numeric_limits<int>::min(),
        std::numeric_limits<int>::max(),
        CellPlayer::Black,
        &alphaBetaMove,
        alphaBetaNodes);

    int normalScore = Minimax::minimax(
        game,
        3,
        CellPlayer::Black,
        &normalMove,
        normalNodes);

    std::cout << "Nodes visited: "
              << normalNodes << " vs " << alphaBetaNodes << '\n';
    std::cout << "Normal score: " << normalScore << '\n';
    std::cout << "Alpha-beta score: " << alphaBetaScore << '\n';

    std::cout << "Normal move: "
              << normalMove.row << ", "
              << normalMove.column << '\n';

    std::cout << "Alpha-beta move: "
              << alphaBetaMove.row << ", "
              << alphaBetaMove.column << '\n';

    std::cout << "Nodes: "
              << normalNodes << " vs "
              << alphaBetaNodes << '\n';

    assert(normalScore == alphaBetaScore);

    assert(normalMove.row == alphaBetaMove.row);
    assert(normalMove.column == alphaBetaMove.column);

    assert(alphaBetaMove.row == 9);
    assert(alphaBetaMove.column == 9);

    printBoard(game.getBoard());
}