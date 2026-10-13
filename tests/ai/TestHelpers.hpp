#ifndef TEST_HELPERS_HPP
#define TEST_HELPERS_HPP

#include "../../engine/include/Board.hpp"
#include "../../engine/include/Move.hpp"

#include <algorithm>
#include <cassert>
#include <string>
#include <vector>

inline const Move *findMove(
    const std::vector<Move> &moves,
    int row,
    int column)
{
    auto iterator = std::find_if(
        moves.begin(),
        moves.end(),
        [row, column](const Move &move)
        {
            return move.row == row &&
                   move.column == column;
        });

    if (iterator == moves.end())
        return nullptr;

    return &(*iterator);
}

inline void assertMovesAreOrdered(
    const std::vector<Move> &moves)
{
    for (std::size_t index = 1;
         index < moves.size();
         index++)
    {
        assert(
            static_cast<int>(moves[index - 1].order) <=
            static_cast<int>(moves[index].order));
    }
}

inline Board createHorizontalPattern(
    const std::string &pattern,
    CellPlayer player)
{
    Board board;
    int row = 9;
    int startColumn = 5;

    for (std::size_t index = 0;
         index < pattern.size();
         index++)
    {
        if (pattern[index] == 'X')
        {
            board.setCell(
                row,
                startColumn + static_cast<int>(index),
                player);
        }
    }

    return board;
}

#endif