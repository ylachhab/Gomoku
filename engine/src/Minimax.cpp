#include "../include/Minimax.hpp"
#include "../include/Evaluator.hpp"
#include "../include/MoveGenerator.hpp"
#include <algorithm>
#include <limits>

namespace
{
    using Clock = std::chrono::steady_clock;

    double elapsedMs(Clock::time_point start)
    {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }

    std::vector<Move> generateMoves(const Game &game, SearchProfile *profile)
    {
        if (profile == nullptr)
            return MoveGenerator::generateOrderMoves(game);

        const auto start = Clock::now();
        auto moves = MoveGenerator::generateOrderMoves(game);
        profile->moveGenerationMs += elapsedMs(start);
        ++profile->moveGenerationCalls;
        return moves;
    }

    int evaluatePosition(const Game &game, CellPlayer aiPlayer, SearchProfile *profile)
    {
        if (profile == nullptr)
            return Evaluator::evaluate(game, aiPlayer);

        const auto start = Clock::now();
        const int score = Evaluator::evaluate(game, aiPlayer);
        profile->evaluationMs += elapsedMs(start);
        ++profile->evaluationCalls;
        return score;
    }

    void reportProfile(SearchResult &result, Clock::time_point start)
    {
        result.profile.totalMs = elapsedMs(start);
        std::cout << "AI turn: " << result.profile.totalMs
                  << " ms | completed depth: " << result.completedDepth
                  << " | nodes: " << result.nodesVisited
                  << " | timeout: " << (result.timedOut ? "true" : "false") << '\n'
                  << "Move generation: " << result.profile.moveGenerationMs
                  << " ms | calls: " << result.profile.moveGenerationCalls << '\n'
                  << "Evaluation: " << result.profile.evaluationMs
                  << " ms | calls: " << result.profile.evaluationCalls << '\n';
    }
}

SearchResult Minimax::findBestMove(const Game &game, CellPlayer aiPlayer,
                                   std::chrono::milliseconds timeLimit)
{
    constexpr int maximumDepth = 20;

    return iterativeDeepening(game, aiPlayer, maximumDepth, timeLimit);
}

SearchResult Minimax::iterativeDeepening(const Game &game, CellPlayer aiPlayer, int maximumDepth,
                                         std::chrono::milliseconds timeLimit)
{
    SearchResult result;
    if (game.getGameStatus() != GameStatus::Playing || game.getCurrentPlayerCell() != aiPlayer ||
        maximumDepth <= 0)
    {
        return result;
    }
    const auto searchStart = Clock::now();
    const auto deadline = searchStart + timeLimit;

    // Legal fallback if depth 1 cannot finish.
    std::vector<Move> fallbackMoves = generateMoves(game, &result.profile);

    if (fallbackMoves.empty())
    {
        reportProfile(result, searchStart);
        return result;
    }

    result.move = fallbackMoves.front();

    Move previousBestMove{-1, -1, CellOrder::Empty};

    for (int depth = 1; depth <= maximumDepth; depth++)
    {
        Move move{-1, -1, CellOrder::Empty};
        std::size_t nodes = 0;
        bool timeOut = false;

        const Move *preferredMove = nullptr;

        if (previousBestMove.row >= 0 && previousBestMove.column >= 0)
        {
            preferredMove = &previousBestMove;
        }

        int score = minimaxAlphaBetaOrder(game, depth, std::numeric_limits<int>::min(),
                                          std::numeric_limits<int>::max(), aiPlayer, &move, nodes,
                                          deadline, timeOut, preferredMove, &result.profile);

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
    reportProfile(result, searchStart);
    return result;
}

int Minimax::minimaxAlphaBetaOrder(const Game &game, int depth, int alpha, int beta,
                                   CellPlayer aiPlayer, Move *selectedMove,
                                   std::size_t &nodesVisited,
                                   const std::chrono::steady_clock::time_point &deadline,
                                   bool &timeOut, const Move *preferredMove, SearchProfile *profile)
{
    if (timeOut || std::chrono::steady_clock::now() >= deadline)
    {
        timeOut = true;
        return 0;
    }
    ++nodesVisited;

    if (game.getGameStatus() != GameStatus::Playing || depth <= 0)
        return evaluatePosition(game, aiPlayer, profile);

    std::vector<Move> moves = generateMoves(game, profile);
    if (moves.empty())
        return evaluatePosition(game, aiPlayer, profile);

    // Search the previous iteration's best move first.
    if (preferredMove != nullptr)
    {
        auto iterator = std::find_if(
            moves.begin(), moves.end(), [preferredMove](const Move &move)
            { return move.row == preferredMove->row && move.column == preferredMove->column; });

        if (iterator != moves.end())
            std::iter_swap(moves.begin(), iterator);
    }

    // The root receives selectedMove; recursive calls pass nullptr.
    const bool isRoot = selectedMove != nullptr;

    const std::size_t quietMoveLimit = isRoot ? 40 : 20;

    std::vector<Move> limitedMoves;
    limitedMoves.reserve(moves.size());

    std::size_t quietMovesAdded = 0;

    for (const Move &move : moves)
    {
        const bool isQuietMove = move.order == CellOrder::Nearby;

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

    int bestVal = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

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

        int value = minimaxAlphaBetaOrder(simulatedGame, depth - 1, alpha, beta, aiPlayer, nullptr,
                                          nodesVisited, deadline, timeOut, nullptr, profile);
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
        return evaluatePosition(game, aiPlayer, profile);
    return bestVal;
}

int Minimax::minimaxAlphaBeta(const Game &game, int depth, int alpha, int beta, CellPlayer aiPlayer,
                              Move *selectedMove, std::size_t &nodesVisited)
{
    ++nodesVisited;
    if (game.getGameStatus() != GameStatus::Playing || depth <= 0)
        return Evaluator::evaluate(game, aiPlayer);

    std::vector<Move> moves = MoveGenerator::generateCandidateMoves(game);
    if (moves.empty())
        return Evaluator::evaluate(game, aiPlayer);

    bool maximizing = game.getCurrentPlayerCell() == aiPlayer;

    int bestVal = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    bool foundChild = false;

    for (const auto &move : moves)
    {
        Game simulatedGame = game;
        if (!simulatedGame.playMove(move.row, move.column))
            continue;

        foundChild = true;

        int value = minimaxAlphaBeta(simulatedGame, depth - 1, alpha, beta, aiPlayer, nullptr,
                                     nodesVisited);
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

int Minimax::minimax(const Game &game, int depth, CellPlayer aiPlayer, Move *selectedMove,
                     std::size_t &nodesVisited)
{
    ++nodesVisited;
    if (game.getGameStatus() != GameStatus::Playing || depth <= 0)
        return Evaluator::evaluate(game, aiPlayer);

    std::vector<Move> moves = MoveGenerator::generateCandidateMoves(game);
    if (moves.empty())
        return Evaluator::evaluate(game, aiPlayer);

    bool maximizing = game.getCurrentPlayerCell() == aiPlayer;

    int bestVal = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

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