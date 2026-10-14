// gui_board.cpp
//
// Minimal SFML board for visually testing Board/Rules/Game by clicking
// stones onto a real 19x19 grid -- the direct graphical equivalent of
// MinilibX for this project. Left click places the current player's
// stone (through Game::playMove, so legality/captures/wins are real);
// right click force-places a raw stone on a secondary debug board
// without touching turn order, for building test positions by hand.
//
// Controls:
//   Left click      : play a move as the current player (Game::playMove)
//   Right click      : force-place current debug color on the raw board
//   Tab              : toggle which board is drawn (game / raw)
//   C                : toggle debug color (black/white) for right-click
//   R                : reset both boards
//   Esc              : quit
//
// Build:
//   g++ -std=c++17 -Wall -Wextra src/gui_board.cpp -o gui_board -lsfml-graphics -lsfml-window -lsfml-system
//
// Run:
//   ./gui_board

#include <SFML/Graphics.hpp>
#include <iostream>
#include <sstream>
#include "../include/Board.hpp"
#include "../include/Rules.hpp"
#include "../include/Game.hpp"
#include "../include/Evaluator.hpp"
#include "../include/Minimax.hpp"
#include <chrono>
#include <string>

static const int CELL = 32;
static const int MARGIN = 40;
static const int WINDOW_SIZE = MARGIN * 2 + CELL * (BOARD_SIZE - 1);
static const int INFO_HEIGHT = 70;

static sf::Vector2i cellAt(int px, int py)
{
    int col = (px - MARGIN + CELL / 2) / CELL;
    int row = (py - MARGIN + CELL / 2) / CELL;
    return {row, col};
}

static void drawBoard(sf::RenderWindow &window, const Board &board, const sf::Font &font, bool showingGame)
{
    // wood-ish background
    sf::RectangleShape bg(sf::Vector2f((float)WINDOW_SIZE, (float)WINDOW_SIZE));
    bg.setFillColor(sf::Color(222, 184, 135));
    window.draw(bg);

    sf::Color lineColor(60, 40, 20);

    for (int i = 0; i < BOARD_SIZE; i++)
    {
        sf::RectangleShape hLine(sf::Vector2f((float)(CELL * (BOARD_SIZE - 1)), 1.f));
        hLine.setPosition((float)MARGIN, (float)(MARGIN + i * CELL));
        hLine.setFillColor(lineColor);
        window.draw(hLine);

        sf::RectangleShape vLine(sf::Vector2f(1.f, (float)(CELL * (BOARD_SIZE - 1))));
        vLine.setPosition((float)(MARGIN + i * CELL), (float)MARGIN);
        vLine.setFillColor(lineColor);
        window.draw(vLine);
    }

    // star points (standard gomoku hoshi at 3,3 / 3,15 / 9,9 / 15,3 / 15,15)
    int stars[][2] = {{3, 3}, {3, 15}, {9, 9}, {15, 3}, {15, 15}};
    for (auto &s : stars)
    {
        sf::CircleShape dot(3.f);
        dot.setFillColor(lineColor);
        dot.setOrigin(3.f, 3.f);
        dot.setPosition((float)(MARGIN + s[1] * CELL), (float)(MARGIN + s[0] * CELL));
        window.draw(dot);
    }

    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int col = 0; col < BOARD_SIZE; col++)
        {
            CellPlayer p = board.getCell(row, col);
            if (p == CellPlayer::Empty)
                continue;

            sf::CircleShape stone(CELL * 0.42f);
            stone.setOrigin(CELL * 0.42f, CELL * 0.42f);
            stone.setPosition((float)(MARGIN + col * CELL), (float)(MARGIN + row * CELL));
            if (p == CellPlayer::Black)
            {
                stone.setFillColor(sf::Color(20, 20, 20));
                stone.setOutlineColor(sf::Color(80, 80, 80));
            }
            else
            {
                stone.setFillColor(sf::Color(245, 245, 245));
                stone.setOutlineColor(sf::Color(120, 120, 120));
            }
            stone.setOutlineThickness(1.f);
            window.draw(stone);
        }
    }

    sf::Text label(showingGame ? "GAME board (Tab to switch)" : "RAW debug board (Tab to switch)", font, 14);
    label.setFillColor(sf::Color::Black);
    label.setPosition(8.f, (float)(WINDOW_SIZE + 4));
    window.draw(label);
}

static void loadRawPattern(
    Board &board,
    const std::string &pattern,
    CellPlayer player)
{
    board = Board();

    int row = BOARD_SIZE / 2;
    int startColumn =
        (BOARD_SIZE - static_cast<int>(pattern.size())) / 2;

    for (std::size_t index = 0;
         index < pattern.size();
         index++)
    {
        if (pattern[index] == 'X')
        {
            board.setCell(
                row,
                startColumn + static_cast<int>(index),
                player);
        }
    }
}

static void printRawEvaluation(
    const Board &board,
    CellPlayer player)
{
    std::cout
        << "Contiguous: "
        << Evaluator::evaluatePatterns(board, player)
        << " | Broken four: "
        << Evaluator::evaluateBrokenFours(board, player)
        << " | Broken three: "
        << Evaluator::evaluateBrokenThrees(board, player)
        << '\n';
}

const CellPlayer humanPlayer = CellPlayer::Black;
const CellPlayer aiPlayer = CellPlayer::White;

int main()
{
    sf::RenderWindow window(sf::VideoMode(WINDOW_SIZE, WINDOW_SIZE + INFO_HEIGHT), "Gomoku Rules Tester");
    window.setFramerateLimit(60);

    sf::Font font;
    bool fontOk = font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    if (!fontOk)
        std::cerr << "warning: could not load font, text will not render\n";

    Game game;
    Board raw;
    CellPlayer debugColor = CellPlayer::Black;
    bool showingGame = true;

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed)
            {
                if (event.key.code == sf::Keyboard::Escape)
                    window.close();
                else if (event.key.code == sf::Keyboard::Tab)
                    showingGame = !showingGame;
                else if (event.key.code == sf::Keyboard::C)
                    debugColor = (debugColor == CellPlayer::Black) ? CellPlayer::White : CellPlayer::Black;
                else if (event.key.code == sf::Keyboard::R)
                {
                    game = Game();
                    raw = Board();
                }
                else if (event.key.code == sf::Keyboard::Num1)
                {
                    loadRawPattern(raw, "X.XXX", debugColor);
                    showingGame = false;
                    printRawEvaluation(raw, debugColor);
                }
                else if (event.key.code == sf::Keyboard::Num2)
                {
                    loadRawPattern(raw, "XX.XX", debugColor);
                    showingGame = false;
                    printRawEvaluation(raw, debugColor);
                }
                else if (event.key.code == sf::Keyboard::Num3)
                {
                    loadRawPattern(raw, "XXX.X", debugColor);
                    showingGame = false;
                    printRawEvaluation(raw, debugColor);
                }
                else if (event.key.code == sf::Keyboard::Num4)
                {
                    loadRawPattern(raw, ".XX.X.", debugColor);
                    showingGame = false;
                    printRawEvaluation(raw, debugColor);
                }
                else if (event.key.code == sf::Keyboard::Num5)
                {
                    loadRawPattern(raw, ".X.XX.", debugColor);
                    showingGame = false;
                    printRawEvaluation(raw, debugColor);
                }
                else if (event.key.code == sf::Keyboard::Num6)
                {
                    loadRawPattern(raw, ".X.X.X.", debugColor);
                    showingGame = false;
                    printRawEvaluation(raw, debugColor);
                }
            }

            if (event.type == sf::Event::MouseButtonPressed)
            {
                sf::Vector2i rc = cellAt(event.mouseButton.x, event.mouseButton.y);
                if (Board::isInside(rc.x, rc.y))
                {
                    if (event.mouseButton.button == sf::Mouse::Left)
                    {
                        if (game.getGameStatus() == GameStatus::Playing &&
                            game.getCurrentPlayerCell() == humanPlayer)
                        {
                            bool ok = game.playMove(rc.x, rc.y);

                            std::cout
                                << "Human move: "
                                << (ok ? "accepted" : "rejected")
                                << '\n';
                        }
                        // bool ok = game.playMove(rc.x, rc.y);
                        // std::cout << "move(" << rc.x << "," << rc.y << ") -> "
                        //           << (ok ? "ok" : "rejected")
                        //           << " | current=" << game.getCurrentPlayer()
                        //           << " status=" << game.getStatus()
                        //           << " winner=" << game.getWinner()
                        //           << " blackCap=" << game.getBlackCapturedStones()
                        //           << " whiteCap=" << game.getWhiteCapturedStones()
                        //           << "\n";
                    }
                    else if (event.mouseButton.button == sf::Mouse::Right)
                    {
                        raw.setCell(rc.x, rc.y, debugColor);
                        bool five = Rules::hasFive(raw, rc.x, rc.y, debugColor);
                        bool dbl = Rules::createsDoubleFreeThree(raw, rc.x, rc.y, debugColor);
                        std::cout << "raw place(" << rc.x << "," << rc.y << "," << (debugColor == CellPlayer::Black ? 'B' : 'W')
                                  << ") hasFive=" << five << " wouldBeDoubleThree(before placing)=" << dbl << "\n";
                    }
                }
            }
        }

        // AI turn
        if (game.getGameStatus() == GameStatus::Playing &&
            game.getCurrentPlayerCell() == aiPlayer)
        {
            SearchResult result = Minimax::findBestMove(
                game,
                aiPlayer,
                std::chrono::milliseconds(500));

            if (result.move.row >= 0 &&
                result.move.column >= 0)
            {
                bool played = game.playMove(
                    result.move.row,
                    result.move.column);

                std::cout
                    << "AI move: ("
                    << result.move.row << ", "
                    << result.move.column << ")"
                    << " score=" << result.score
                    << " depth=" << result.completedDepth
                    << " nodes=" << result.nodesVisited
                    << " timedOut=" << result.timedOut
                    << " played=" << played
                    << '\n';
            }
        }


        window.clear(sf::Color(250, 240, 220));
        drawBoard(window, showingGame ? game.getBoard() : raw, font, showingGame);

        std::ostringstream info;
        if (showingGame)
        {
            info << "Current: " << game.getCurrentPlayer()
                 << "   Status: " << game.getStatus()
                 << "   Winner: " << game.getWinner()
                 << "   B-captured: " << game.getBlackCapturedStones()
                 << "   W-captured: " << game.getWhiteCapturedStones();
        }
        else
        {
            int contiguous =
                Evaluator::evaluatePatterns(raw, debugColor);

            int brokenFour =
                Evaluator::evaluateBrokenFours(raw, debugColor);

            int brokenThree =
                Evaluator::evaluateBrokenThrees(raw, debugColor);

            info
                << "Debug: "
                << (debugColor == CellPlayer::Black
                        ? "Black"
                        : "White")
                << "   Contiguous: " << contiguous
                << "   Broken4: " << brokenFour
                << "   Broken3: " << brokenThree;
        }

        if (fontOk)
        {
            sf::Text infoText(info.str(), font, 13);
            infoText.setFillColor(sf::Color::Black);
            infoText.setPosition(8.f, (float)(WINDOW_SIZE + 24));
            window.draw(infoText);

            sf::Text hint(
                "1-3=broken fours  4-5=broken threes  "
                "6=invalid spaced three  Tab=switch  C=color  R=reset",
                font,
                11);
            hint.setFillColor(sf::Color(80, 80, 80));
            hint.setPosition(8.f, (float)(WINDOW_SIZE + 46));
            window.draw(hint);
        }

        window.display();
    }

    return 0;
}
