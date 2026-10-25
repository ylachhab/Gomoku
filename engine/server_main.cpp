#include "Rules.hpp"
#include "AI.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>
#include <chrono>
#include <utility>

std::string resultToString(MoveResult r)
{
    switch (r)
    {
    case MOVE_OK:
        return "OK";
    case MOVE_OCCUPIED:
        return "OCCUPIED";
    case MOVE_DOUBLE_THREE:
        return "DOUBLE_THREE";
    case MOVE_WIN_ALIGNMENT:
        return "WIN_ALIGNMENT";
    case MOVE_WIN_ALIGNMENT_CONFERM:
        return "WIN_ALIGNMENT";
    case MOVE_WIN_CAPTURE:
        return "WIN_CAPTURE";
    case MOVE_DENIED:
        return "NOT_YOUR_TURN";
    case GAME_OVER:
        return "GAME_OVER";
    }
    return "UNKNOWN";
}

std::string colorToString(Cell c)
{
    return (c == BLACK) ? "BLACK" : "WHITE";
}

std::string extraJson(const Rules &board)
{
    std::ostringstream o;
    o << ",\"captured\":[";
    const auto &cap = board.getLastCaptured();
    for (size_t i = 0; i < cap.size(); i++)
    {
        if (i)
            o << ",";
        o << "[" << cap[i].first << "," << cap[i].second << "]";
    }
    o << "],\"capturesBlack\":" << board.getCaptureStones(BLACK)
      << ",\"capturesWhite\":" << board.getCaptureStones(WHITE);
    return o.str();
}

void sendError(const std::string &code, const std::string &message)
{
    std::cout << "{\"type\":\"error\",\"code\":\"" << code
              << "\",\"message\":\"" << message << "\"}" << std::endl;
}

void sendNoLegalMove(Cell player, double ms)
{
    // No winner is assigned: the subject does not specify a forfeiture rule
    // for a position with no legal moves.
    std::cout << "{\"type\":\"game_over\",\"result\":\"NO_LEGAL_MOVE\","
              << "\"winner\":null,\"player\":\"" << colorToString(player)
              << "\",\"timeMs\":" << ms << "}" << std::endl;
}

int main()
{
    Rules board;
    Cell aiColor = WHITE;
    Cell humanColor = BLACK;
    bool pvai = true;
    bool gameOver = false;
    AI ai(board, aiColor);

    std::string line;
    try
    {
        while (std::getline(std::cin, line))
        {
            std::istringstream iss(line);
            std::string command;
            iss >> command;

            if (command == "MOVE")
            {
                int x = -1, y = -1;
                if (!(iss >> x >> y))
                {
                    sendError("INVALID", "Expected MOVE x y with integer coordinates");
                    continue;
                }

                if (!board.isInside(x, y))
                {
                    sendError("INVALID", "Coordinates must be between 0 and 18");
                    continue;
                }
                if (gameOver)
                {
                    sendError("GAME_OVER", "The game is over, start a new one");
                    continue;
                }

                if (pvai && board.getplayer() != humanColor)
                {
                    sendError("NOT_YOUR_TURN", "It is the AI's turn");
                    continue;
                }

                Cell mover = board.getplayer();
                MoveResult result = board.applyMove(x, y);

                Cell winner = EMPTY;
                if (result == MOVE_WIN_ALIGNMENT_CONFERM)
                    winner = board.getPendingWinner();
                else if (result == MOVE_WIN_ALIGNMENT || result == MOVE_WIN_CAPTURE)
                    winner = mover;
                if (winner != EMPTY)
                    gameOver = true;

                std::cout << "{"
                          << "\"type\":\"move\","
                          << "\"x\":" << x << ","
                          << "\"y\":" << y << ","
                          << "\"player\":\"" << colorToString(mover) << "\","
                          << "\"result\":\"" << resultToString(result) << "\","
                          << "\"winner\":" << (winner == EMPTY ? std::string("null") : "\"" + colorToString(winner) + "\"")
                          << extraJson(board)
                          << "}" << std::endl;
            }
            else if (command == "AI_MOVE")
            {
                if (gameOver)
                {
                    sendError("GAME_OVER", "The game is over, start a new one");
                    continue;
                }
                if (!pvai)
                {
                    sendError("INVALID", "AI_MOVE is only available in pvai mode");
                    continue;
                }
                if (board.getplayer() != aiColor)
                {
                    sendError("NOT_YOUR_TURN", "It is the human's turn");
                    continue;
                }

                auto start = std::chrono::steady_clock::now();
                std::pair<int, int> move = ai.findBestAIMove();
                auto end = std::chrono::steady_clock::now();
                double ms = std::chrono::duration<double, std::milli>(end - start).count();

                if (!board.isInside(move.first, move.second))
                {
                    gameOver = true;
                    sendNoLegalMove(board.getplayer(), ms);
                    continue;
                }

                Cell mover = board.getplayer();
                MoveResult result = board.applyMove(move.first, move.second);

                Cell winner = Cell::EMPTY;
                if (result == MOVE_WIN_ALIGNMENT_CONFERM)
                    winner = board.getPendingWinner();
                else if (result == MOVE_WIN_ALIGNMENT || result == MOVE_WIN_CAPTURE)
                    winner = mover;
                if (winner != EMPTY)
                    gameOver = true;

                std::cout << "{"
                          << "\"type\":\"move\","
                          << "\"x\":" << move.first << ","
                          << "\"y\":" << move.second << ","
                          << "\"player\":\"" << colorToString(mover) << "\","
                          << "\"result\":\"" << resultToString(result) << "\","
                          << "\"winner\":" << (winner == EMPTY ? std::string("null") : "\"" + colorToString(winner) + "\"")
                          << ",\"timeMs\":" << ms
                          << extraJson(board)
                          << "}" << std::endl;
            }
            else if (command == "HINT")
            {
                if (gameOver)
                {
                    sendError("GAME_OVER", "The game is over, start a new one");
                    continue;
                }
                if (pvai)
                {
                    sendError("INVALID", "HINT is only available in pvp mode");
                    continue;
                }

                // Search for whoever is to move, WITHOUT playing the move.
                Cell turn = board.getplayer();
                ai.setColor(turn);

                auto start = std::chrono::steady_clock::now();
                std::pair<int, int> move = ai.findBestAIMove();
                auto end = std::chrono::steady_clock::now();

                double ms = std::chrono::duration<double, std::milli>(end - start).count();

                if (!board.isInside(move.first, move.second))
                {
                    gameOver = true;
                    sendNoLegalMove(turn, ms);
                    continue;
                }

                std::cout << "{"
                          << "\"type\":\"suggest\","
                          << "\"x\":" << move.first << ","
                          << "\"y\":" << move.second << ","
                          << "\"player\":\"" << colorToString(turn) << "\","
                          << "\"timeMs\":" << ms
                          << "}" << std::endl;
            }
            else if (command == "NEW_GAME")
            {
                std::string mode, color;
                iss >> mode >> color;

                if (mode != "pvai" && mode != "pvp")
                {
                    sendError("INVALID", "Mode must be pvai or pvp");
                    continue;
                }
                if (color != "black" && color != "white")
                {
                    sendError("INVALID", "Color must be black or white");
                    continue;
                }

                pvai = (mode == "pvai");
                if (pvai)
                {
                    humanColor = (color == "black") ? BLACK : WHITE;
                    aiColor = (humanColor == BLACK) ? WHITE : BLACK;
                    ai.setColor(aiColor);
                }

                board.reset();
                gameOver = false;
                std::cout << "{\"type\":\"new_game\",\"ok\":true}" << std::endl;
            }

            else
            {
                sendError("INVALID", "Unknown command");
            }
        }
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "Unknown error occurred." << std::endl;
    }
    return 0;
}
