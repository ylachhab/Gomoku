#ifndef BOARD_HPP
#define BOARD_HPP

#include "iostream"
#include "array"

const int BOARD_SIZE = 5;
const int BOARD_AREA = BOARD_SIZE * BOARD_SIZE;

enum class CellState {
    Empty,
    Black,
    White
};

class Board {
    private:
        std::array<CellState, BOARD_AREA> cell{};
        static const int getIndex(int row, int column) {
            if (row < 0 || row >= BOARD_SIZE || column < 0 || column >= BOARD_SIZE) {
                throw std::out_of_range("Row or column is out of bounds");
            }
            return row * BOARD_SIZE + column;
        }
    public:
        CellState getCell(int row, int column) const {
            return cell.at(getIndex(row, column));
        }

        void setCell(int row, int column, CellState state) {
            cell.at(getIndex(row, column)) = state;
        }

        std::array<CellState, BOARD_AREA> getCells() const {
            return cell;
        }

};

#endif // BOARD_HPP