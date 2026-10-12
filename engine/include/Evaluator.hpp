#ifndef EVALUATOR_HPP
#define EVALUATOR_HPP

#include "Game.hpp"

class Evaluator
{
private:
    static int patternScore(int length, int openEnds);
    static int evaluatePatterns(const Board &board, CellPlayer player);
    static int evaluateBrokenFours(const Board &board, CellPlayer player);
    static int evaluateBrokenThrees(const Board &board, CellPlayer player);
    static int evaluateBrokenPatterns(const Board &board, CellPlayer player);
    static int evaluateCaptureThreats(const Game &game, CellPlayer player);
public:
    static int evaluate(const Game &game, CellPlayer aiPlayer);
};

#endif