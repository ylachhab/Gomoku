#ifndef MINIMAX_HPP
#define MINIMAX_HPP

#include "Game.hpp"
#include "Move.hpp"
#include <chrono>
#include <cstddef>

struct SearchResult
{
    Move move{-1, -1, CellOrder::Empty};
    int score = 0;
    int completedDepth = 0;
    std::size_t nodesVisited = 0;
    bool timedOut = false;
};

class Minimax
{
public:
    static SearchResult findBestMove(
        const Game &game,
        CellPlayer aiPlayer,
        std::chrono::milliseconds timeLimit);
    static SearchResult iterativeDeepening(const Game &game,
                                           CellPlayer aiPlayer,
                                           int maximumDepth,
                                           std::chrono::milliseconds timeLimit);
    static int minimaxAlphaBetaOrder(const Game &game,
                                     int depth,
                                     int alpha,
                                     int beta,
                                     CellPlayer aiPlayer,
                                     Move *selectedMove,
                                     std::size_t &nodesVisited,
                                     const std::chrono::steady_clock::time_point &deadline,
                                     bool &timeOut,
                                     const Move *preferredMove = nullptr);
    // static int minimaxAlphaBetaOrder(const Game &game,
    //                                  int depth,
    //                                  int alpha,
    //                                  int beta,
    //                                  CellPlayer aiPlayer,
    //                                  Move *selectedMove,
    //                                  std::size_t &nodesVisited,
    //                                  const std::chrono::steady_clock::time_point &deadline,
    //                                  bool &timeOut);
    static int minimaxAlphaBeta(const Game &game, int depth, int alpha, int beta, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited);
    static int minimax(const Game &game, int depth, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited);
};

#endif