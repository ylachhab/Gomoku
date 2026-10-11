#ifndef MOVEGENERATOR_HPP
#define MOVEGENERATOR_HPP

#include "Game.hpp"
#include "Move.hpp"
#include <vector>

class MoveGenerator
{
private:
    static bool hasNearbyStone(const Board &board, int row, int column, int radius);

public:
    static std::vector<Move> generateLegalMoves(const Game &game);
    static std::vector<Move> generateCandidateMoves(const Game &game);
    static std::vector<Move> generateOrderMoves(const Game &game);
};

#endif