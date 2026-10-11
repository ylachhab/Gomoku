#include "Rules.hpp"
#include "AI.hpp"
#include <cstdio>

int main() {
    Rules board;
    AI ai(board, BLACK);

    // Place stones using the 2-argument signature
    board.placeStone(9, 9);   
    board.placeStone(10, 10); 
    board.placeStone(11, 11); 
    board.placeStone(8, 10);  
    board.placeStone(12, 9);
    board.placeStone(9, 10); 
    board.placeStone(11, 10);

    printf("=== Board State Initialized ===\n");
    board.printBoard();

    // Test candidate selection and scoring for Black's turn
    Cell currentTurn = BLACK;
    auto topCandidates = ai.selectCandidates(currentTurn);

    printf("\n=== Top AI Candidates for BLACK ===\n");
    printf("Total top candidates selected: %zu\n", topCandidates.size());

    int rank = 1;
    for (const auto& move : topCandidates) {
        // Adjust .x and .y depending on how your Move struct is named 
        // (if they are first/second or x/y)
        printf("Rank %2d -> Coordinate: (%2d, %2d) | Score: %d\n", 
               rank++, move.x, move.y, move.score);
    }

    return 0;
}