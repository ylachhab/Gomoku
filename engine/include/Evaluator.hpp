#ifndef EVALUATOR_HPP
#define EVALUATOR_HPP

#include "Game.hpp"

class Evaluator
{
private:
    static int evaluatePatterns(const Board &board, CellPlayer player);
    static int evaluateBrokenPatterns(const Board &board, CellPlayer player);

public:
    static int evaluate(const Game &game, CellPlayer aiPlayer);
};

#endif