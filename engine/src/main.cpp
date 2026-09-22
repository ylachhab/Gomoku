#include <iostream>
#include "../include/Board.hpp"

char printMoves(CellState state) {
    if (state == CellState::Black)
        return 'B';
    else if (state == CellState::White)
        return 'W';
    else
        return '-';
}

int main() {
    Board board;
    board.setCell(4, 2, CellState::Black);
    for(int i = 0 ; i < BOARD_SIZE; i++) {
        for(int j = 0; j < BOARD_SIZE; j++){
            std::cout << printMoves(board.getCell(i, j));
        }
        std::cout << '\n';
    }
    return 0;
}