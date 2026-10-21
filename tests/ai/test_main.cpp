#include <iostream>

void runMoveGeneratorTests();
void runEvaluatorTests();
void runMinimaxTests();

int main()
{
    runMoveGeneratorTests();
    runEvaluatorTests();
    runMinimaxTests();

    std::cout << "All tests passed\n";
    return 0;
}

/*
g++ -std=c++17 -O2 -Wall -Wextra \
    tests/ai/test_main.cpp \
    tests/ai/MoveGeneratorTests.cpp \
    tests/ai/EvaluatorTests.cpp \
    tests/ai/Evaluator_reference.cpp \
    tests/ai/MinimaxTests.cpp \
    engine/src/Evaluator.cpp \
    engine/src/MoveGenerator.cpp \
    engine/src/Minimax.cpp \
    -o /tmp/gomoku_ai_tests
*/
