// Intentionally include the implementation to compare its internal scoring
// helpers with both legality modes without exposing benchmark switches or counters in the engine API.
// Build this file alone with Evaluator_reference.cpp; do not link Evaluator.cpp.
#include "../../engine/src/Evaluator.cpp"
#include "BenchmarkPositions.hpp"
#include "Evaluator_reference.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    enum class LegalityState : unsigned char
    {
        Unknown,
        Legal,
        Illegal
    };

    struct LegalityCache
    {
        std::array<LegalityState, BOARD_AREA> black{};
        std::array<LegalityState, BOARD_AREA> white{};

        LegalityState &stateFor(int square, CellPlayer player)
        {
            return player == CellPlayer::Black ? black[square] : white[square];
        }

        bool isLegal(const Board &board, int square, CellPlayer player)
        {
            LegalityState &state = stateFor(square, player);
            if (state == LegalityState::Unknown)
            {
                const bool legal = Game::isLegalMove(
                    board, square / BOARD_SIZE, square % BOARD_SIZE, player);
                state = legal ? LegalityState::Legal : LegalityState::Illegal;
            }
            return state == LegalityState::Legal;
        }
    };

    struct CountingCachedLegality
    {
        LegalityCache cache;
        std::size_t checks = 0;
        std::size_t hits = 0;

        bool isLegal(const Board &board, int square, CellPlayer player)
        {
            if (cache.stateFor(square, player) == LegalityState::Unknown)
                ++checks;
            else
                ++hits;
            return cache.isLegal(board, square, player);
        }
    };

    struct CountingUncachedLegality
    {
        std::size_t checks = 0;
        bool isLegal(const Board &board, int square, CellPlayer player)
        {
            ++checks;
            return Game::isLegalMove(board, square / BOARD_SIZE, square % BOARD_SIZE, player);
        }
    };

    // Use one compiled function for BOTH timed modes. Comparing separate
    // template instantiations can be biased by different compiler inlining.
    // Counters stay outside this timed policy.
    struct TimedLegality
    {
        bool cached;
        std::array<LegalityState, BOARD_AREA> black;
        std::array<LegalityState, BOARD_AREA> white;

        explicit TimedLegality(bool useCache) : cached(useCache)
        {
            if (cached)
            {
                black.fill(LegalityState::Unknown);
                white.fill(LegalityState::Unknown);
            }
        }

        bool isLegal(const Board &board, int square, CellPlayer player)
        {
            if (!cached)
                return Game::isLegalMove(board, square / BOARD_SIZE, square % BOARD_SIZE, player);
            LegalityState &state = player == CellPlayer::Black ? black[square] : white[square];
            if (state == LegalityState::Unknown)
                state = Game::isLegalMove(board, square / BOARD_SIZE, square % BOARD_SIZE, player)
                    ? LegalityState::Legal : LegalityState::Illegal;
            return state == LegalityState::Legal;
        }
    };

    int timedEvaluation(const Game &game, CellPlayer player, bool cached)
    {
        TimedLegality legality(cached);
        return evaluatePositionUsing(game, player, legality);
    }

    using Evaluation = int (*)(const Game &, CellPlayer, bool);

    double measure(bool cached, const Game &game, int iterations, int expected)
    {
        // Volatile pointer forces real calls and prevents constant-mode cloning
        // or hoisting identical-position work out of the loop.
        Evaluation volatile call = timedEvaluation;
        long long checksum = 0;
        const auto start = std::chrono::steady_clock::now();
        for (int index = 0; index < iterations; ++index)
            checksum += call(game, game.getCurrentPlayerCell(), cached);
        const double microseconds = std::chrono::duration<double, std::micro>(
            std::chrono::steady_clock::now() - start).count();
        if (checksum != static_cast<long long>(expected) * iterations)
            throw std::runtime_error("Evaluation checksum mismatch");
        return microseconds / iterations;
    }

    double median(std::vector<double> samples)
    {
        std::sort(samples.begin(), samples.end());
        const std::size_t middle = samples.size() / 2;
        return samples.size() % 2 == 0 ? (samples[middle - 1] + samples[middle]) / 2 : samples[middle];
    }

    int positiveInteger(const char *argument)
    {
        std::size_t consumed = 0;
        const std::string text = argument;
        const int value = std::stoi(text, &consumed);
        if (consumed != text.size() || value <= 0)
            throw std::runtime_error("Expected a positive integer");
        return value;
    }
}

int main(int argc, char **argv)
{
    try
    {
        if (argc == 2 && std::string(argv[1]) == "--help")
        {
            std::cout << "Usage: evaluator_benchmark [iterations=2000] [rounds=5]\n";
            return 0;
        }
        if (argc > 3)
            throw std::runtime_error("Usage: evaluator_benchmark [iterations] [rounds]");
        const int iterations = argc > 1 ? positiveInteger(argv[1]) : 2000;
        const int rounds = argc > 2 ? positiveInteger(argv[2]) : 5;
        auto fixtures = BenchmarkFixtures::positions();
        Game shared;
        const int stones[][2] = {{9, 7}, {9, 8}, {9, 10}, {9, 11},
                                {7, 9}, {8, 9}, {10, 9}, {11, 9}};
        int filler = 0;
        for (const auto &stone : stones)
        {
            BenchmarkFixtures::play(shared, stone[0], stone[1]);
            BenchmarkFixtures::play(shared, 0, filler);
            filler += 2;
        }
        fixtures.push_back({"shared_gap_stress", shared, {}});

        std::cout << "Full evaluation, " << iterations << " calls per round, " << rounds
                  << " alternating-order rounds; 16 warm-up calls per policy/position.\n"
                  << "Counts are from a separate untimed pass, per evaluation.\n"
                  << "position,uncached_median_us,cached_median_us,cached_change_percent,"
                     "uncached_checks,cached_checks,cache_hits,hit_percent\n"
                  << std::fixed << std::setprecision(3);
        std::vector<double> ordinaryChanges;
        for (const auto &fixture : fixtures)
        {
            const Game &game = fixture.game;
            for (CellPlayer player : {CellPlayer::Black, CellPlayer::White})
            {
                const int expected = EvaluatorReference::evaluate(game, player);
                if (timedEvaluation(game, player, true) != expected ||
                    timedEvaluation(game, player, false) != expected ||
                    Evaluator::evaluate(game, player) != expected)
                    throw std::runtime_error("Reference mismatch: " + fixture.name);
            }
            const CellPlayer player = game.getCurrentPlayerCell();
            const int expected = EvaluatorReference::evaluate(game, player);
            const BoardLines lines = extractBoardLines(game.getBoard());
            CountingCachedLegality cachedCounts;
            CountingUncachedLegality directCounts;
            const auto cachedScores = evaluateLinesUsing(game.getBoard(), lines, PatternOptions{}, cachedCounts);
            const auto directScores = evaluateLinesUsing(game.getBoard(), lines, PatternOptions{}, directCounts);
            if (cachedScores.black != directScores.black || cachedScores.white != directScores.white ||
                directCounts.checks != cachedCounts.checks + cachedCounts.hits)
                throw std::runtime_error("Counter/score mismatch: " + fixture.name);
            if (fixture.name == "shared_gap_stress" && cachedCounts.hits == 0)
                throw std::runtime_error("Stress fixture must exercise cache reuse");

            measure(false, game, 16, expected);
            measure(true, game, 16, expected);
            std::vector<double> uncached, cached;
            for (int round = 0; round < rounds; ++round)
            {
                if (round % 2 == 0)
                {
                    uncached.push_back(measure(false, game, iterations, expected));
                    cached.push_back(measure(true, game, iterations, expected));
                }
                else
                {
                    cached.push_back(measure(true, game, iterations, expected));
                    uncached.push_back(measure(false, game, iterations, expected));
                }
            }
            const double directUs = median(uncached);
            const double cachedUs = median(cached);
            const double change = (cachedUs / directUs - 1) * 100;
            const double hitPercent = directCounts.checks ? cachedCounts.hits * 100.0 / directCounts.checks : 0;
            std::cout << fixture.name << ',' << directUs << ',' << cachedUs << ',' << change << ','
                      << directCounts.checks << ',' << cachedCounts.checks << ',' << cachedCounts.hits
                      << ',' << hitPercent << '\n';
            if (fixture.name != "shared_gap_stress")
                ordinaryChanges.push_back(change);
        }
        double sum = 0;
        for (double change : ordinaryChanges)
            sum += change;
        std::cout << "Mean per-position change (10 ordinary fixtures; stress excluded): "
                  << sum / ordinaryChanges.size() << "% (negative means cached is faster)\n"
                  << "Reference and counter checks: PASS\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Evaluation benchmark error: " << error.what() << '\n';
        return 1;
    }
}
