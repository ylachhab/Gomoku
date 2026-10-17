Run commands from the repository root. Compile benchmarks with optimization and
without `-DNDEBUG`, because the position setup uses assertions.

```sh
g++ -std=c++17 -O2 -Wall -Wextra tests/ai/benchmark.cpp engine/src/Minimax.cpp engine/src/MoveGenerator.cpp engine/src/Evaluator.cpp -o /tmp/gomoku_benchmark
/tmp/gomoku_benchmark
```

Each position gets a 500 ms budget. The summary includes the fallback move
ordering and all iterations, including the interrupted iteration. Move generation
and evaluation are timed separately; copying games, playing moves, pruning and
other search work account for the rest. Timing adds a small measurement overhead.
`completedDepth` counts fully completed iterations, not the interrupted depth.
These opening samples measure performance, not overall playing strength.

Run the AI regression suite separately (the benchmark has its own main):

```sh
g++ -std=c++17 -O2 -Wall -Wextra tests/ai/test_main.cpp tests/ai/MoveGeneratorTests.cpp tests/ai/EvaluatorTests.cpp tests/ai/MinimaxTests.cpp engine/src/Minimax.cpp engine/src/MoveGenerator.cpp engine/src/Evaluator.cpp -o /tmp/gomoku_ai_tests
/tmp/gomoku_ai_tests
```
