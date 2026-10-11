#include <SFML/Graphics.hpp>
#include "include/Rules.hpp"
#include "include/AI.hpp"
#include <iostream>
#include <cmath>
#include <chrono>

const int BOARD_SIZE = 19;
const int CELL_SIZE = 40;
const int MARGIN = 40;
const int WINDOW_SIZE = MARGIN * 2 + CELL_SIZE * (BOARD_SIZE - 1);
const float STONE_RADIUS = 16.f;

const int AI_SEARCH_DEPTH = 10;

bool pixelToBoard(int pixelX, int pixelY, int &outX, int &outY) {
    float fx = (pixelX - MARGIN) / (float)CELL_SIZE;
    float fy = (pixelY - MARGIN) / (float)CELL_SIZE;
    int bx = (int)std::round(fx);
    int by = (int)std::round(fy);

    if (bx < 0 || bx >= BOARD_SIZE || by < 0 || by >= BOARD_SIZE)
        return false;

    float dx = fx - bx;
    float dy = fy - by;
    if (std::sqrt(dx * dx + dy * dy) > 0.35f)
        return false;

    outX = bx;
    outY = by;
    return true;
}

int boardToPixel(int coord) {
    return MARGIN + coord * CELL_SIZE;
}

void drawGrid(sf::RenderWindow &window) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        sf::Vertex hLine[] = {
            sf::Vertex(sf::Vector2f(MARGIN, MARGIN + i * CELL_SIZE), sf::Color::Black),
            sf::Vertex(sf::Vector2f(MARGIN + (BOARD_SIZE - 1) * CELL_SIZE, MARGIN + i * CELL_SIZE), sf::Color::Black)
        };
        window.draw(hLine, 2, sf::Lines);

        sf::Vertex vLine[] = {
            sf::Vertex(sf::Vector2f(MARGIN + i * CELL_SIZE, MARGIN), sf::Color::Black),
            sf::Vertex(sf::Vector2f(MARGIN + i * CELL_SIZE, MARGIN + (BOARD_SIZE - 1) * CELL_SIZE), sf::Color::Black)
        };
        window.draw(vLine, 2, sf::Lines);
    }
}

void drawStones(sf::RenderWindow &window, const Rules &board) {
    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            Cell c = board.getCell(x, y);
            if (c == EMPTY)
                continue;

            sf::CircleShape stone(STONE_RADIUS);
            stone.setOrigin(STONE_RADIUS, STONE_RADIUS);
            stone.setPosition((float)boardToPixel(x), (float)boardToPixel(y));
            stone.setFillColor(c == BLACK ? sf::Color::Black : sf::Color::White);
            stone.setOutlineThickness(1.f);
            stone.setOutlineColor(sf::Color(60, 60, 60));
            window.draw(stone);
        }
    }
}

std::pair<int, int> findBestAIMove(AI &ai, Rules &board, Cell aiColor) {
    auto start = std::chrono::steady_clock::now();
    double timeLimit = 0.45; // leave a small safety margin under 0.5s

    std::pair<int, int> bestMoveOverall = {-1, -1};

    for (int depth = 1; depth <= 10; depth++) {
        double elapsed = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();
        if (elapsed >= timeLimit)
            break;

        auto candidates = ai.selectCandidates(aiColor, 10);
        int bestScore = -1000000;
        std::pair<int, int> bestMoveThisDepth = {-1, -1};
        int alpha = -1000000, beta = 1000000;

        for (const auto &m : candidates) {
            board.placeStone(m.x, m.y);
            int score = ai.minimax(depth - 1, alpha, beta, false);
            board.undoStone(m.x, m.y);

            if (score > bestScore) {
                bestScore = score;
                bestMoveThisDepth = {m.x, m.y};
            }
            if (score > alpha)
                alpha = score;
        }

        bestMoveOverall = bestMoveThisDepth;
    }

    return bestMoveOverall;
}

bool applyMove(Rules &board, int x, int y, Cell mover, bool &gameOver, std::string &statusMessage) {
    int capturesBefore = board.getCaptureStones(mover);

    if (!board.placeStone(x, y)) {
        statusMessage = "Illegal move (occupied or out of bounds)";
        return false;
    }

    board.checkCapture(x, y, mover);
    bool captured = (board.getCaptureStones(mover) != capturesBefore);

    if (board.isDoubleThree(x, y, mover) && !captured) {
        board.undoStone(x, y);
        statusMessage = "Illegal move (double-three)";
        return false;
    }

    if (board.checkWin(x, y, mover)) {
        statusMessage = (mover == BLACK ? "Black" : std::string("White")) + " wins by alignment!";
        gameOver = true;
    } else if (board.checkCapture(x, y, mover)) {
        statusMessage = (mover == BLACK ? "Black" : std::string("White")) + " wins by capture!";
        gameOver = true;
    } else {
        Cell next = board.getplayer();
        statusMessage = (next == BLACK ? "Black's turn" : "White's turn (AI thinking...)");
    }
    return true;
}

int main() {
    sf::RenderWindow window(sf::VideoMode(WINDOW_SIZE, WINDOW_SIZE), "Gomoku vs AI");
    Rules board;

    Cell aiColor = WHITE;
    AI ai(board, aiColor);

    // Load a font for the game over banner (common paths on Linux / 42 workstations)
    sf::Font font;
    bool fontLoaded = font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
    if (!fontLoaded) {
        // Fallback path check
        font.loadFromFile("/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf");
    }

    bool gameOver = false;
    std::string statusMessage = "Black's turn";
    std::string lastDisplayedMessage = "";

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left &&
                !gameOver &&
                board.getplayer() == BLACK) {

                int bx, by;
                if (pixelToBoard(event.mouseButton.x, event.mouseButton.y, bx, by)) {
                    Cell mover = board.getplayer();
                    applyMove(board, bx, by, mover, gameOver, statusMessage);
                }
            }
        }

        if (!gameOver && board.getplayer() == WHITE) {
            window.setTitle("Gomoku vs AI - AI thinking...");
            window.clear(sf::Color(220, 179, 92));
            drawGrid(window);
            drawStones(window, board);
            window.display();

            auto start = std::chrono::steady_clock::now();
            auto move = findBestAIMove(ai, board, aiColor);
            auto end = std::chrono::steady_clock::now();
            double seconds = std::chrono::duration<double>(end - start).count();

            printf("AI picked (%d, %d) in %.1f seconds\n", move.first, move.second, seconds);

            if (move.first != -1) {
                applyMove(board, move.first, move.second, aiColor, gameOver, statusMessage);
                char timeBuffer[64];
                std::snprintf(timeBuffer, sizeof(timeBuffer), " (%.1fs)", seconds);
                statusMessage += timeBuffer;
            } else {
                statusMessage = "AI found no candidate move!";
                gameOver = true;
            }
        }

        if (statusMessage != lastDisplayedMessage) {
            window.setTitle("Gomoku vs AI - " + statusMessage);
            lastDisplayedMessage = statusMessage;
        }

        // Render Frame
        window.clear(sf::Color(220, 179, 92));
        drawGrid(window);
        drawStones(window, board);

        // Visual Game Over Banner Overlay & Text
        if (gameOver) {
            sf::RectangleShape overlay(sf::Vector2f((float)WINDOW_SIZE, 120.f));
            overlay.setPosition(0.f, (float)(WINDOW_SIZE / 2 - 60));
            overlay.setFillColor(sf::Color(20, 20, 20, 220));
            overlay.setOutlineThickness(2.f);
            overlay.setOutlineColor(sf::Color(220, 179, 92));
            window.draw(overlay);

            sf::Text winText;
            winText.setFont(font);
            winText.setString(statusMessage);
            winText.setCharacterSize(26);
            winText.setFillColor(sf::Color(255, 215, 0)); // Gold text color

            // Center the text inside the overlay box
            sf::FloatRect textRect = winText.getLocalBounds();
            winText.setOrigin(textRect.left + textRect.width / 2.0f,
                              textRect.top + textRect.height / 2.0f);
            winText.setPosition(sf::Vector2f((float)WINDOW_SIZE / 2.0f, (float)WINDOW_SIZE / 2.0f));

            window.draw(winText);
        }

        window.display();
    }

    return 0;
}