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