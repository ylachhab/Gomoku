#ifndef EVALUATOR_REFERENCE_HPP
#define EVALUATOR_REFERENCE_HPP

#include "../../engine/include/Game.hpp"

class EvaluatorReference
{
private:
    static int patternScore(int length, int openEnds);

public:
    static int evaluateBrokenPatterns(const Board &board, CellPlayer player);
    static int evaluateBrokenFours(const Board &board, CellPlayer player);
    static int evaluateCaptureThreats(const Game &game, CellPlayer player);
    static int evaluateBrokenThrees(const Board &board, CellPlayer player);
    static int evaluatePatterns(const Board &board, CellPlayer player);
    static int evaluate(const Game &game, CellPlayer aiPlayer);

    static constexpr int WIN_SCORE = 1000000;
};

#endif