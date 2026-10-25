#define main gomokuServerMain
#include "../../engine/server_main.cpp"
#undef main
#include <cassert>

int main()
{
    Rules board;
    AI ai(board, BLACK);
    assert(ai.findBestAIMove() == std::make_pair(9, 9));
    assert(board.placeStone(9, 9));
    ai.setColor(WHITE);
    const auto before = board.getPlacedStones();
    const Cell turn = board.getplayer();
    const auto move = ai.findBestAIMove();
    assert(board.isInside(move.first, move.second));
    assert(board.isEmpty(move.first, move.second));
    assert(board.getPlacedStones() == before && board.getplayer() == turn);

    // BLACK's center move would create horizontal and vertical free threes.
    Rules forbidden;
    for (const auto &p : std::vector<std::pair<int, int>>{{8, 9}, {10, 9}, {9, 8}, {9, 10}})
    {
        assert(forbidden.placeStone(p.first, p.second));
        assert(forbidden.placeStone(0, static_cast<int>(forbidden.getPlacedStones().size())));
    }
    assert(forbidden.isDoubleThree(9, 9, BLACK));
    AI forbiddenAI(forbidden, BLACK);
    const auto candidates = forbiddenAI.selectCandidatesFast(BLACK, 361);
    for (const auto &candidate : candidates)
        assert(candidate.x != 9 || candidate.y != 9);
    assert(forbidden.placeStone(12, 12));
    assert(forbidden.placeStone(10, 10));
    assert(forbidden.placeStone(18, 18));
    assert(forbidden.placeStone(11, 11));
    assert(forbidden.isDoubleThree(9, 9, BLACK));
    assert(forbidden.wouldCapture(9, 9, BLACK));
    const auto capturingCandidates = forbiddenAI.selectCandidatesFast(BLACK, 361);
    bool captureAllowed = false;
    for (const auto &candidate : capturingCandidates)
        if (candidate.x == 9 && candidate.y == 9)
            captureAllowed = true;
    assert(captureAllowed);

    // Fill the board without applying win checks to isolate candidate exhaustion.
    Rules full;
    for (int y = 0; y < full.getBoardSize(); ++y)
        for (int x = 0; x < full.getBoardSize(); ++x)
            assert(full.placeStone(x, y));
    AI fullAI(full, full.getplayer());
    assert(fullAI.findBestAIMove() == std::make_pair(-1, -1));

    std::ostringstream output;
    auto *previous = std::cout.rdbuf(output.rdbuf());
    sendNoLegalMove(BLACK, 12.5);
    std::cout.rdbuf(previous);
    assert(output.str() == "{\"type\":\"game_over\",\"result\":\"NO_LEGAL_MOVE\",\"winner\":null,\"player\":\"BLACK\",\"timeMs\":12.5}\n");
    std::cout << "All AI move-legality tests passed.\n";
}
