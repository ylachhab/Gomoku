#include "../include/Minimax.hpp"
#include "../include/Evaluator.hpp"
#include "../include/MoveGenerator.hpp"
#include <limits>
#include <algorithm>

SearchResult Minimax::findBestMove(
    const Game &game,
    CellPlayer aiPlayer,
    std::chrono::milliseconds timeLimit)
{
    constexpr int maximumDepth = 20;

    return iterativeDeepening(
        game,
        aiPlayer,
        maximumDepth,
        timeLimit);
}

SearchResult Minimax::iterativeDeepening(
    const Game &game,
    CellPlayer aiPlayer,
    int maximumDepth,
    std::chrono::milliseconds timeLimit)
{
    SearchResult result;
    if (game.getGameStatus() != GameStatus::Playing ||
        game.getCurrentPlayerCell() != aiPlayer ||
        maximumDepth <= 0)
    {
        return result;
    }
    const auto deadline = std::chrono::steady_clock::now() + timeLimit;

    // Legal fallback if depth 1 cannot finish.
    std::vector<Move> fallbackMoves =
        MoveGenerator::generateOrderMoves(game);

    if (fallbackMoves.empty())
        return result;

    result.move = fallbackMoves.front();

    Move previousBestMove{
        -1,
        -1,
        CellOrder::Empty};

    for (int depth = 1; depth <= maximumDepth; depth++)
    {
        Move move{-1, -1, CellOrder::Empty};
        std::size_t nodes = 0;
        bool timeOut = false;

        const auto iterationStart =
            std::chrono::steady_clock::now();

        const Move *preferredMove = nullptr;

        if (previousBestMove.row >= 0 &&
            previousBestMove.column >= 0)
        {
            preferredMove = &previousBestMove;
        }

        int score = minimaxAlphaBetaOrder(game, depth, std::numeric_limits<int>::min(),
                                          std::numeric_limits<int>::max(), aiPlayer, &move, nodes, deadline, timeOut, preferredMove);

        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - iterationStart);

        std::cout
            << "Search depth " << depth
            << " | nodes " << nodes
            << " | time " << elapsed.count() << "ms"
            << " | timeout " << std::boolalpha << timeOut
            << '\n';

        result.nodesVisited += nodes;

        if (timeOut)
        {
            result.timedOut = true;
            break;
        }

        if (move.row >= 0 && move.column >= 0)
        {
            result.move = move;
            previousBestMove = move;
        }

        result.score = score;
        result.completedDepth = depth;

        if (score == Evaluator::WIN_SCORE)
            break; // Found a winning move, no need to search deeper.
    }
    return result;
}

int Minimax::minimaxAlphaBetaOrder(const Game &game, int depth, int alpha, int beta,
                                   CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited,
                                   const std::chrono::steady_clock::time_point &deadline, bool &timeOut,
                                   const Move *preferredMove)
{
    if (timeOut || std::chrono::steady_clock::now() >= deadline)
    {
        timeOut = true;
        return 0;
    }
    ++nodesVisited;

    if (game.getGameStatus() != GameStatus::Playing || depth <= 0)
        return Evaluator::evaluate(game, aiPlayer);

    std::vector<Move> moves = MoveGenerator::generateOrderMoves(game);
    if (moves.empty())
        return Evaluator::evaluate(game, aiPlayer);

    // Search the previous iteration's best move first.
    if (preferredMove != nullptr)
    {
        auto iterator = std::find_if(
            moves.begin(),
            moves.end(),
            [preferredMove](const Move &move)
            {
                return move.row == preferredMove->row &&
                       move.column == preferredMove->column;
            });

        if (iterator != moves.end())
            std::iter_swap(moves.begin(), iterator);
    }

    // The root receives selectedMove; recursive calls pass nullptr.
    const bool isRoot = selectedMove != nullptr;

    const std::size_t quietMoveLimit =
        isRoot ? 40 : 20;

    std::vector<Move> limitedMoves;
    limitedMoves.reserve(moves.size());

    std::size_t quietMovesAdded = 0;

    for (const Move &move : moves)
    {
        const bool isQuietMove =
            move.order == CellOrder::Nearby;

        if (isQuietMove)
        {
            if (quietMovesAdded >= quietMoveLimit)
                continue;

            ++quietMovesAdded;
        }

        // Tactical moves are always kept.
        limitedMoves.push_back(move);
    }

    moves.swap(limitedMoves);

    bool maximizing = game.getCurrentPlayerCell() == aiPlayer;

    int bestVal = maximizing
                      ? std::numeric_limits<int>::min()
                      : std::numeric_limits<int>::max();

    bool foundChild = false;

    for (const auto &move : moves)
    {
        if (std::chrono::steady_clock::now() >= deadline)
        {
            timeOut = true;
            return 0;
        }

        Game simulatedGame = game;
        if (!simulatedGame.playMove(move.row, move.column))
            continue;

        foundChild = true;

        int value = minimaxAlphaBetaOrder(simulatedGame, depth - 1, alpha, beta, aiPlayer, nullptr, nodesVisited, deadline, timeOut, nullptr);
        if (timeOut)
            return 0;
        if (maximizing)
        {
            if (value > bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
            alpha = std::max(alpha, bestVal);
        }
        else
        {
            if (value < bestVal)
            {
                bestVal = value;
                if (selectedMove != nullptr)
                    *selectedMove = move;
            }
            beta = std::min(beta, bestVal);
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