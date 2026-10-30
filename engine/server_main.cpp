#include "Rules.hpp"
#include "AI.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>
#include <cstdio>
#include <cstdlib>
#include <new>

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

int main()
{
    try
    {
        Rules board;
        Cell aiColor = WHITE;
        Cell humanColor = BLACK;
        bool pvai = true;
        bool aivai = false;
        bool gameOver = false;
        AI ai(board, aiColor);
        std::string line;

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

                if (aivai)
                {
                    sendError("NOT_YOUR_TURN", "Both players are AI-controlled");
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
                if (!pvai && !aivai)
                {
                    sendError("INVALID", "AI_MOVE is only available in pvai or aivai mode");
                    continue;
                }
                if (pvai && board.getplayer() != aiColor)
                {
                    sendError("NOT_YOUR_TURN", "It is the human's turn");
                    continue;
                }

                if (aivai)
                {
                    ai.setColor(board.getplayer());
                    ai.resetSearch();
                }
                auto start = std::chrono::steady_clock::now();
                std::pair<int, int> move = ai.findBestAIMove();
                auto end = std::chrono::steady_clock::now();
                double ms = std::chrono::duration<double, std::milli>(end - start).count();

                if (!board.isInside(move.first, move.second))
                {
                    sendError("INVALID", "AI found no move");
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
                if (aivai)
                {
                    sendError("NOT_YOUR_TURN", "Both players are AI-controlled");
                    continue;
                }
                if (pvai && board.getplayer() != humanColor)
                {
                    sendError("NOT_YOUR_TURN", "It is the human's turn");
                    continue;
                }

                // Search for whoever is to move, WITHOUT playing the move.
                Cell turn = board.getplayer();
                ai.setColor(turn);
                auto start = std::chrono::steady_clock::now();
                std::pair<int, int> move = ai.findBestAIMove();
                auto end = std::chrono::steady_clock::now();
                ai.setColor(aiColor); // restore the AI's real color
                double ms = std::chrono::duration<double, std::milli>(end - start).count();

                if (!board.isInside(move.first, move.second))
                {
                    sendError("INVALID", "No move found");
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
                std::string mode, color, difficulty;
                iss >> mode >> color >> difficulty;
                if (difficulty.empty()) // if difficulty empty set it to hard
                    difficulty = "hard";

                if (mode != "pvai" && mode != "pvp" && mode != "aivai")
                {
                    sendError("INVALID", "Mode must be pvai, pvp or aivai");
                    continue;
                }
                if (color != "black" && color != "white")
                {
                    sendError("INVALID", "Color must be black or white");
                    continue;
                }
                if (!ai.setDifficulty(difficulty)) // set difficulty
                {
                    sendError("INVALID", "difficulty must be easy, medium or hard");
                    continue;
                }

                pvai = (mode == "pvai");
                aivai = (mode == "aivai");
                humanColor = (color == "black") ? BLACK : WHITE;
                aiColor = (humanColor == BLACK) ? WHITE : BLACK;
                ai.setColor(aiColor);
                ai.resetSearch(); // reset the ai data

                board.reset();
                gameOver = false;
                std::cout << "{\"type\":\"new_game\",\"ok\":true}" << std::endl;
            }

            else
            {
                std::cerr << "Unknown command: " << command << std::endl;
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        // Keep this path allocation-free, including its diagnostic.
        std::fputs("Error: not enough memory for the game engine.\n", stderr);
        return EXIT_FAILURE;
    }
    catch (const std::exception &e)
    {
        std::fputs("Error: ", stderr);
        std::fputs(e.what(), stderr);
        std::fputc('\n', stderr);
        return EXIT_FAILURE;
    }
    catch (...)
    {
        std::fputs("Unknown error occurred.\n", stderr);
        return EXIT_FAILURE;
    }
    return 0;
}
