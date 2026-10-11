#ifndef MINIMAX_HPP
#define MINIMAX_HPP

#include "Game.hpp"
#include "Move.hpp"
#include <cstddef>

class Minimax
{
private:
public:
    static int minimaxAlphaBetaOrder(const Game &game, int depth, int alpha, int beta, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited);
    static int minimaxAlphaBeta(const Game &game, int depth, int alpha, int beta, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited);
    static int minimax(const Game &game, int depth, CellPlayer aiPlayer, Move *selectedMove, std::size_t &nodesVisited);
};

#endif