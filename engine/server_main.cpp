#include "Rules.hpp"
#include "AI.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>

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

int main()
{
    Rules board;
    Cell aiColor = WHITE;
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
                    std::cout
                        << "{\"type\":\"error\",\"message\":\"Expected MOVE x y with integer coordinates\"}"
                        << std::endl;
                    continue;
                }

                if (!board.isInside(x, y))
                {
                    std::cout
                        << "{\"type\":\"error\",\"message\":\"Coordinates must be between 0 and 18\"}"
                        << std::endl;
                    continue;
                }

                Cell mover = board.getplayer();
                MoveResult result = board.applyMove(x, y);

                Cell winner = EMPTY;
                if (result == MOVE_WIN_ALIGNMENT_CONFERM)
                    winner = board.getPendingWinner();
                else if (result == MOVE_WIN_ALIGNMENT || result == MOVE_WIN_CAPTURE)
                    winner = mover;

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
                auto start = std::chrono::steady_clock::now();
                std::pair<int, int> move = ai.findBestAIMove();
                auto end = std::chrono::steady_clock::now();
                double ms = std::chrono::duration<double, std::milli>(end - start).count();

                Cell mover = board.getplayer();
                MoveResult result = board.applyMove(move.first, move.second);

                Cell winner = Cell::EMPTY;
                if (result == MOVE_WIN_ALIGNMENT_CONFERM)
                    winner = board.getPendingWinner();
                else if (result == MOVE_WIN_ALIGNMENT || result == MOVE_WIN_CAPTURE)
                    winner = mover;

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
            else if (command == "NEW_GAME")
            {
                board.reset();
                std::cout << "{\"type\":\"new_game\",\"ok\":true}" << std::endl;
            }
            else
            {
                std::cerr << "Unknown command: " << command << std::endl;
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