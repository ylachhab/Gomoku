#ifndef MINIMAX_HPP
#define MINIMAX_HPP

#include "Game.hpp"
#include "Move.hpp"

class Minimax
{
private:
public:
    static int minimax(const Game &game, int depth, CellPlayer aiPlayer, Move *selectedMove = nullptr);
};

#endif