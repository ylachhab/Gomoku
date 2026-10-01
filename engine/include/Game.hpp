#ifndef GAME_HPP
#define GAME_HPP

#include "Board.hpp"
#include "Rules.hpp"
#include <string>

enum class GameStatus
{
    Playing,
    BlackWon,
    WhiteWon,
    Draw
};

class Game
{
private:
    Board board;
    CellPlayer player = CellPlayer::Black;
    int blackCapturedStones = 0;
    int whiteCapturedStones = 0;
    CellPlayer winner = CellPlayer::Empty;
    GameStatus status = GameStatus::Playing;

    void switchPlayer()
    {
        if (player == CellPlayer::Black)
            player = CellPlayer::White;
        else
            player = CellPlayer::Black;
    }
    bool isDraw(const Board &board)
    {
        for (int i = 0; i < BOARD_SIZE; i++)
        {
            for (int j = 0; j < BOARD_SIZE; j++)
            {
                if (board.isEmptyCell(i, j))
                    return false;
            }
        }
        return true;
    }

public:
    //----Getters----
    std::string getCurrentPlayer() const
    {
        if (player == CellPlayer::Black)
            return "Black";
        else if (player == CellPlayer::White)
            return "White";
        else
            return "Empty";
    }
    std::string getWinner() const
    {
        if (winner == CellPlayer::Black)
            return "Black";
        else if (winner == CellPlayer::White)
            return "White";
        else
            return "Empty";
    }
    std::string getStatus() const
    {
        if (status == GameStatus::Playing)
            return "Playing";
        else if (status == GameStatus::BlackWon)
            return "Black Won";
        else if (status == GameStatus::WhiteWon)
            return "White Won";
        else
            return "Draw";
    }
    int getBlackCapturedStones() const
    {
        return blackCapturedStones;
    }
    int getWhiteCapturedStones() const
    {
        return whiteCapturedStones;
    }
    const Board &getBoard() const
    {
        return board;
    }

    static bool isLegalMove(const Board &board, int row, int column, CellPlayer player)
    {
        if (!Board::isInside(row, column) || !board.isEmptyCell(row, column))
            return false;

        Board simulatedBoard = board;
        simulatedBoard.setCell(row, column, player);
        if (Rules::applyCaptures(simulatedBoard, row, column, player) > 0)
            return true;
        if (Rules::createsDoubleFreeThree(board, row, column, player))
            return false;
        return true;
    }

    bool playMove(int row, int column)
    {
        if (status != GameStatus::Playing)
            return false;
        
        if (!isLegalMove(board, row, column, player))
            return false;

        if (!board.placeStone(row, column, player))
            return false;

        int capturedPairs = Rules::applyCaptures(board, row, column, player);
        if (player == CellPlayer::Black)
            blackCapturedStones += capturedPairs * 2;
        else
            whiteCapturedStones += capturedPairs * 2;

        bool wonByCapture = blackCapturedStones >= 10 || whiteCapturedStones >= 10;

        bool wonByAlignment = Rules::hasFive(board, row, column, player);

        bool wonByBreakFive = Rules::canBreakFive(board, row, column, player, (player == CellPlayer::Black) ? CellPlayer::White : CellPlayer::Black);

        if ((wonByAlignment && !wonByBreakFive) || wonByCapture)
        {
            winner = player;
            if (player == CellPlayer::Black)
                status = GameStatus::BlackWon;
            else
                status = GameStatus::WhiteWon;
            return true;
        }

        if (isDraw(board))
        {
            status = GameStatus::Draw;
            return true;
        }
        switchPlayer();
        return true;
    }
};

#endif