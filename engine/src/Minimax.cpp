#include "../include/Minimax.hpp"
#include "../include/Evaluator.hpp"
#include "../include/MoveGenerator.hpp"
#include <limits>
#include <algorithm>

int Minimax::minimax(const Game &game, int depth, CellPlayer aiPlayer, Move *selectedMove)
{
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

        int value = minimax(simulatedGame, depth - 1, aiPlayer, nullptr);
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