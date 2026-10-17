#include "../../engine/include/Minimax.hpp"
#include <cassert>
#include <iostream>

static void benchmark(const Game &game, const char *label)
{
    std::cout << "Position: " << label << '\n';
    const SearchResult result = Minimax::findBestMove(
        game, game.getCurrentPlayerCell(), std::chrono::milliseconds(500));
    assert(Game::isLegalMove(game.getBoard(), result.move.row,
                             result.move.column, game.getCurrentPlayerCell()));
}

int main()
{
    Game game;
    benchmark(game, "empty board");
    assert(game.playMove(9, 9));
    benchmark(game, "one stone");
    assert(game.playMove(9, 10));
    assert(game.playMove(10, 9));
    assert(game.playMove(8, 9));
    benchmark(game, "four stones");
    assert(game.playMove(10, 10));
    assert(game.playMove(8, 10));
    assert(game.playMove(11, 11));
    assert(game.playMove(7, 8));
    benchmark(game, "eight stones");
}
