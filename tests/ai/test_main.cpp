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

// g++ -std=c++17 -Wall -Wextra \
//     tests/ai/test_main.cpp \
//     tests/ai/MoveGeneratorTests.cpp \
//     tests/ai/EvaluatorTests.cpp \
//     tests/ai/MinimaxTests.cpp \
//     engine/src/Evaluator.cpp \
//     engine/src/MoveGenerator.cpp \
//     engine/src/Minimax.cpp \
//     -Iinclude \
//     -o gomoku_tests