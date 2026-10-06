#ifndef MOVEGENERATOR_HPP
#define MOVEGENERATOR_HPP

#include "Game.hpp"
#include "Move.hpp"
#include <vector>

class MoveGenerator
{
public:
    static std::vector<Move> generateLegalMoves(const Game &game);
};

#endif