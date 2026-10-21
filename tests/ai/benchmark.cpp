#include "BenchmarkPositions.hpp"
#include "../../engine/include/Minimax.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
    using Clock = std::chrono::steady_clock;
    using BenchmarkFixtures::positions;
    using BenchmarkFixtures::Coordinate;

    int positiveInteger(const std::string &value)
    {
        std::size_t consumed = 0;
        const int number = std::stoi(value, &consumed);
        if (consumed != value.size() || number <= 0)
            throw std::runtime_error("Expected a positive integer: " + value);
        return number;
    }
}

int main(int argc, char **argv)
{
    try
    {
        int runs = 3;
        int budgetMs = 500;
        std::string csvPath;
        for (int index = 1; index < argc; ++index)
        {
            const std::string option = argv[index];
            if (option == "--help")
            {
                std::cout << "Usage: benchmark [--runs N] [--budget-ms N] [--csv PATH]\n";
                return 0;
            }
            if (option != "--runs" && option != "--budget-ms" && option != "--csv")
                throw std::runtime_error("Unknown option: " + option);
            if (++index == argc)
                throw std::runtime_error("Missing value for " + option);
            if (option == "--runs")
                runs = positiveInteger(argv[index]);
            else if (option == "--budget-ms")
                budgetMs = positiveInteger(argv[index]);
            else
                csvPath = argv[index];
        }

        const auto fixtures = positions();
        // Validate expected coordinates separately from whether the AI finds them.
        for (const auto &position : fixtures)
        {
            if (position.game.getGameStatus() != GameStatus::Playing)
                throw std::runtime_error("Finished fixture: " + position.name);
            for (const auto &move : position.expectedMoves)
                if (!Game::isLegalMove(position.game.getBoard(), move.first, move.second,
                                       position.game.getCurrentPlayerCell()))
                    throw std::runtime_error("Illegal expected move in " + position.name);
        }

        std::ofstream csv;
        if (!csvPath.empty())
        {
            csv.open(csvPath);
            if (!csv)
                throw std::runtime_error("Cannot open CSV: " + csvPath);
            csv << "position,run,budget_ms,wall_ms,profile_ms,completed_depth,nodes,nodes_per_second,"
                   "generation_ms,evaluation_ms,generation_calls,evaluation_calls,"
                   "timed_out,over_budget,legal,expected_ok,row,column,score\n";
            csv << std::fixed << std::setprecision(3);
        }

        std::cout << "Runs per position: " << runs << " | budget: " << budgetMs
                  << " ms | coordinates are zero-based\n";
        bool passed = true;
        for (const auto &position : fixtures)
        {
            double totalMs = 0, maximumMs = 0, generationMs = 0, evaluationMs = 0;
            std::size_t nodes = 0;
            int minimumDepth = 100, maximumDepth = 0;
            int expectedHits = 0, legalMoves = 0, overruns = 0, timeouts = 0;
            for (int run = 1; run <= runs; ++run)
            {
                std::cout << "\nPosition: " << position.name << " | run " << run << '\n';
                const auto start = Clock::now();
                const SearchResult search = Minimax::findBestMove(
                    position.game, position.game.getCurrentPlayerCell(),
                    std::chrono::milliseconds(budgetMs));
                // Includes the whole API call, including its profiling output.
                const double wallMs = std::chrono::duration<double, std::milli>(
                    Clock::now() - start).count();
                const bool legal = Game::isLegalMove(position.game.getBoard(),
                    search.move.row, search.move.column, position.game.getCurrentPlayerCell());
                const bool expected = position.expectedMoves.empty() ||
                    std::find(position.expectedMoves.begin(), position.expectedMoves.end(),
                              Coordinate{search.move.row, search.move.column}) != position.expectedMoves.end();
                const bool overBudget = wallMs > budgetMs;
                const double nps = wallMs > 0 ? search.nodesVisited * 1000.0 / wallMs : 0;
                passed = passed && legal && expected;
                totalMs += wallMs;
                maximumMs = std::max(maximumMs, wallMs);
                generationMs += search.profile.moveGenerationMs;
                evaluationMs += search.profile.evaluationMs;
                nodes += search.nodesVisited;
                minimumDepth = std::min(minimumDepth, search.completedDepth);
                maximumDepth = std::max(maximumDepth, search.completedDepth);
                expectedHits += expected;
                legalMoves += legal;
                overruns += overBudget;
                timeouts += search.timedOut;
                std::cout << "Move: (" << search.move.row << ',' << search.move.column
                          << ") | legal: " << legal << " | expected: "
                          << (position.expectedMoves.empty() ? "n/a" : (expected ? "pass" : "FAIL"))
                          << " | wall: " << wallMs << " ms | nodes/s: " << nps << '\n';
                if (csv.is_open())
                    csv << position.name << ',' << run << ',' << budgetMs << ',' << wallMs << ','
                        << search.profile.totalMs << ',' << search.completedDepth << ','
                        << search.nodesVisited << ',' << nps << ','
                        << search.profile.moveGenerationMs << ',' << search.profile.evaluationMs << ','
                        << search.profile.moveGenerationCalls << ',' << search.profile.evaluationCalls << ','
                        << search.timedOut << ',' << overBudget << ',' << legal << ','
                        << (position.expectedMoves.empty() ? "" : (expected ? "1" : "0")) << ','
                        << search.move.row << ',' << search.move.column << ',' << search.score << '\n';
            }
            std::cout << std::fixed << std::setprecision(3)
                      << "SUMMARY " << position.name << " | ms avg/max: " << totalMs / runs
                      << '/' << maximumMs << " | depth min/max: " << minimumDepth << '/' << maximumDepth
                      << " | nodes/s: " << (totalMs > 0 ? nodes * 1000.0 / totalMs : 0)
                      << " | generation/evaluation avg ms: " << generationMs / runs << '/' << evaluationMs / runs
                      << " | legal: " << legalMoves << '/' << runs
                      << " | expected: " << (position.expectedMoves.empty() ? "n/a" :
                          std::to_string(expectedHits) + "/" + std::to_string(runs))
                      << " | timeouts: " << timeouts << " | over budget: " << overruns << '/' << runs << '\n';
        }
        if (csv.is_open())
        {
            csv.flush();
            if (!csv)
                throw std::runtime_error("Could not write CSV: " + csvPath);
        }
        std::cout << "\nTactical/legal checks: " << (passed ? "PASS" : "FAIL") << '\n';
        return passed ? 0 : 1;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Benchmark error: " << error.what() << '\n';
        return 1;
    }
}
