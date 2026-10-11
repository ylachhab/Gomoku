#include "../include/Minimax.hpp"
#include "../include/Evaluator.hpp"
#include "../include/MoveGenerator.hpp"
#include <limits>
#include <algorithm>

int Minimax::minimaxAlphaBetaOrder(const Game &game, int depth, int alpha, int beta, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited)
{
    ++nodesVisited;
    if (game.getGameStatus() != GameStatus::Playing || depth <= 0)
        return Evaluator::evaluate(game, aiPlayer);

    std::vector<Move> moves = MoveGenerator::generateOrderMoves(game);
    if (moves.empty())
        return Evaluator::evaluate(game, aiPlayer);

    bool maximizing = game.getCurrentPlayerCell() == aiPlayer;

    int bestVal = maximizing
                      ? std::numeric_limits<int>::min()
                      : std::numeric_limits<int>::max();

    bool foundChild = false;

    for (const auto &move : moves)
    {
        Game simulatedGame = game;
        if (!simulatedGame.playMove(move.row, move.column))
            continue;

        foundChild = true;

        int value = minimaxAlphaBeta(simulatedGame, depth - 1, alpha, beta, aiPlayer, nullptr, nodesVisited);
        if (maximizing)
        {
            if (value > bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
            alpha = std::max(alpha, value);
            if (beta <= alpha)
                break;
        }
        else
        {
            if (value < bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
            beta = std::min(beta, value);
            if (beta <= alpha)
                break;
        }
        if (beta <= alpha)
            break;
    }
    if (!foundChild)
        return Evaluator::evaluate(game, aiPlayer);
    return bestVal;
}

int Minimax::minimaxAlphaBeta(const Game &game, int depth, int alpha, int beta, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited)
{
    ++nodesVisited;
    if (game.getGameStatus() != GameStatus::Playing || depth <= 0)
        return Evaluator::evaluate(game, aiPlayer);

    std::vector<Move> moves = MoveGenerator::generateCandidateMoves(game);
    if (moves.empty())
        return Evaluator::evaluate(game, aiPlayer);

    bool maximizing = game.getCurrentPlayerCell() == aiPlayer;

    int bestVal = maximizing
                      ? std::numeric_limits<int>::min()
                      : std::numeric_limits<int>::max();

    bool foundChild = false;

    for (const auto &move : moves)
    {
        Game simulatedGame = game;
        if (!simulatedGame.playMove(move.row, move.column))
            continue;

        foundChild = true;

        int value = minimaxAlphaBeta(simulatedGame, depth - 1, alpha, beta, aiPlayer, nullptr, nodesVisited);
        if (maximizing)
        {
            if (value > bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
            alpha = std::max(alpha, value);
            if (beta <= alpha)
                break;
        }
        else
        {
            if (value < bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
            beta = std::min(beta, value);
            if (beta <= alpha)
                break;
        }
        if (beta <= alpha)
            break;
    }
    if (!foundChild)
        return Evaluator::evaluate(game, aiPlayer);
    return bestVal;
}

int Minimax::minimax(const Game &game, int depth, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited)
{
    ++nodesVisited;
    if (game.getGameStatus() != GameStatus::Playing || depth <= 0)
        return Evaluator::evaluate(game, aiPlayer);

    std::vector<Move> moves = MoveGenerator::generateCandidateMoves(game);
    if (moves.empty())
        return Evaluator::evaluate(game, aiPlayer);

    bool maximizing = game.getCurrentPlayerCell() == aiPlayer;

    int bestVal = maximizing
                      ? std::numeric_limits<int>::min()
                      : std::numeric_limits<int>::max();

    bool foundChild = false;

    for (const auto &move : moves)
    {
        Game simulatedGame = game;
        if (!simulatedGame.playMove(move.row, move.column))
            continue;

        foundChild = true;

        int value = minimax(simulatedGame, depth - 1, aiPlayer, nullptr, nodesVisited);
        if (maximizing)
        {
            if (value > bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
        }
        else
        {
            if (value < bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
        }
    }
    if (!foundChild)
        return Evaluator::evaluate(game, aiPlayer);
    return bestVal;
}