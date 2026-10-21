#ifndef BENCHMARK_POSITIONS_HPP
#define BENCHMARK_POSITIONS_HPP

#include "../../engine/include/Game.hpp"
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace BenchmarkFixtures
{
    using Coordinate = std::pair<int, int>;

    struct Position
    {
        std::string name;
        Game game;
        std::vector<Coordinate> expectedMoves;
    };

    inline void play(Game &game, int row, int column)
    {
        if (!game.playMove(row, column))
            throw std::runtime_error("Invalid fixture move: " + std::to_string(row) +
                                     "," + std::to_string(column));
    }

    inline Game replay(std::initializer_list<Coordinate> moves)
    {
        Game game;
        for (const auto &move : moves)
            play(game, move.first, move.second);
        if (game.getGameStatus() != GameStatus::Playing)
            throw std::runtime_error("Benchmark fixture is already finished");
        return game;
    }

    inline std::vector<Position> positions()
    {
        std::vector<Position> result;
        Game opening;
        result.push_back({"empty_board", opening, {}});
        play(opening, 9, 9);
        result.push_back({"one_stone", opening, {}});
        play(opening, 9, 10);
        play(opening, 10, 9);
        play(opening, 8, 9);
        result.push_back({"four_stones", opening, {}});
        play(opening, 10, 10);
        play(opening, 8, 10);
        play(opening, 11, 11);
        play(opening, 7, 8);
        result.push_back({"eight_stones", opening, {}});

        Game middle = opening;
        for (const auto &move : {Coordinate{11, 8}, {6, 10}, {12, 8}, {6, 11},
                                 {10, 7}, {5, 10}, {13, 9}, {7, 12}})
            play(middle, move.first, move.second);
        result.push_back({"middle_game", middle, {}});

        result.push_back({"immediate_win", replay({
            {9, 5}, {0, 0}, {9, 6}, {0, 2},
            {9, 7}, {1, 0}, {9, 8}, {1, 2}}), {{9, 4}, {9, 9}}});
        result.push_back({"forced_block", replay({
            {9, 4}, {9, 5}, {0, 0}, {9, 6},
            {0, 2}, {9, 7}, {1, 0}, {9, 8}}), {{9, 9}}});
        result.push_back({"break_pending_five", replay({
            {9, 5}, {11, 7}, {10, 7}, {0, 0}, {9, 6}, {0, 2},
            {9, 7}, {2, 0}, {9, 8}, {2, 2}, {9, 9}}), {{8, 7}}});

        // White has captured four pairs and can win by capturing a fifth pair,
        // even though Black has just made a five elsewhere on the board.
        Game capture;
        for (int row : {0, 2, 4, 6})
        {
            play(capture, row, 1);
            play(capture, row, 3);
            play(capture, row, 2);
            play(capture, row, 0);
        }
        if (capture.getWhiteCapturedStones() != 8)
            throw std::runtime_error("Capture fixture must have eight captured stones");
        play(capture, 16, 1);
        play(capture, 16, 3);
        play(capture, 16, 2);
        play(capture, 18, 18);
        result.push_back({"capture_race", capture, {{16, 0}}});
        for (int column = 5; column < 10; ++column)
        {
            play(capture, 12, column);
            if (column < 9)
                play(capture, 18, (column - 5) * 2);
        }
        result.push_back({"capture_win_vs_five", capture, {{16, 0}}});
        return result;
    }

}

#endif
