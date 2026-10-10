#ifndef BOARD_HPP
#define BOARD_HPP

#include "iostream"
#include "array"

const int BOARD_SIZE = 19;
const int BOARD_AREA = BOARD_SIZE * BOARD_SIZE;

enum class CellPlayer
{
    Empty,
    Black,
    White
};

class Board
{
private:
    std::array<CellPlayer, BOARD_AREA> cell{};
    static int getIndex(int row, int column)
    {
        if (!isInside(row, column))
        {
            throw std::out_of_range("Row or column is out of bounds");
        }
        return row * BOARD_SIZE + column;
    }

public:
    static bool isInside(int row, int column)
    {
        return row >= 0 && row < BOARD_SIZE &&
               column >= 0 && column < BOARD_SIZE;
    }
    CellPlayer getCell(int row, int column) const
    {
        return cell.at(getIndex(row, column));
    }

    void setCell(int row, int column, CellPlayer player)
    {
        cell.at(getIndex(row, column)) = player;
    }

    bool isEmptyCell(int row, int column) const
    {
        return isInside(row, column) && getCell(row, column) == CellPlayer::Empty;
    }

    bool isBoardEmpty() const
    {
        for (const auto &c : cell)
        {
            if (c != CellPlayer::Empty)
            {
                return false;
            }
        }
        return true;
    }

    bool placeStone(int row, int column, CellPlayer player)
    {
        if (player == CellPlayer::Empty || !isEmptyCell(row, column))
        {
            return false;
        }
        setCell(row, column, player);
        return true;
    }
};

#endif // BOARD_HPP