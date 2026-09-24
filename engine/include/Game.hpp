#ifndef GAME_HPP
#define GAME_HPP

#include "Board.hpp"
#include "Rules.hpp"
#include <iostream>

enum class GameStatus
{
    Playing,
    BlackWon,
    WhiteWon,
    Drow
};

class Game
{
private:
    Board board;
    CellPlayer player = CellPlayer::Black;
    int blackCapturedStone = 0;
    int whiteCapturedStone = 0;
    CellPlayer winner = CellPlayer::Empty;
    GameStatus status = GameStatus::Playing;

public:
    //----Getters----
    std::string getCurrentPlayer() const {
        if (player == CellPlayer::Black)
            return "Black";
        else if (player == CellPlayer::White)
            return "White";
        else
            return "Empty";
    }
    std::string getWinner() const {
        if (winner == CellPlayer::Black)
            return "Black";
        else if (winner == CellPlayer::White)
            return "White";
        else
            return "Empty";
    }
    std::string getStatus() const {
        if (status == GameStatus::Playing)
            return "Playing";
        else if (status == GameStatus::BlackWon)
            return "Black Won";
        else if (status == GameStatus::WhiteWon)
            return "White Won";
        else
            return "Draw";
    }
    int getBlackCapturedStones() const {
        return blackCapturedStone;
    }
    int getWhiteCapturedStones() const {
        return whiteCapturedStone;
    }
    const Board &getBoard() const
    {
        return board;
    }

    void switchPlayer()
    {
        if (player == CellPlayer::Black)
            player = CellPlayer::White;
        else if (player == CellPlayer::White)
            player = CellPlayer::Black;
    }

    bool playMove(int row, int column)
    {
        if (status != GameStatus::Playing)
            return false;

        if (!board.placeStone(row, column, player))
            return false;

        bool wonByAlignment = Rules::hasFive(board, row, column, player);

        int capturedPairs = Rules::applyCaptures(board, row, column, player);
        if (player == CellPlayer::Black)
            blackCapturedStone += capturedPairs * 2;
        else if (player == CellPlayer::White)
            whiteCapturedStone += capturedPairs * 2;

        bool wonByCapture = blackCapturedStone >= 10 || whiteCapturedStone >= 10;

        if (wonByAlignment || wonByCapture)
        {
            winner = player;
            if (player == CellPlayer::Black)
                status = GameStatus::BlackWon;
            if (player == CellPlayer::White)
                status = GameStatus::WhiteWon;
            return true;
        }
        switchPlayer();
        return true;
    }
};

#endif