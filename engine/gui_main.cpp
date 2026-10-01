#include <SFML/Graphics.hpp>
#include "include/Rules.hpp"
#include <iostream>
#include <cmath>

const int BOARD_SIZE = 19;
const int CELL_SIZE = 40;
const int MARGIN = 40;
const int WINDOW_SIZE = MARGIN * 2 + CELL_SIZE * (BOARD_SIZE - 1);
const float STONE_RADIUS = 16.f;

// Convert a pixel position to the nearest board coordinate.
// Returns false if the click is too far from any intersection.
bool pixelToBoard(int pixelX, int pixelY, int &outX, int &outY) {
    float fx = (pixelX - MARGIN) / (float)CELL_SIZE;
    float fy = (pixelY - MARGIN) / (float)CELL_SIZE;
    int bx = (int)std::round(fx);
    int by = (int)std::round(fy);

    if (bx < 0 || bx >= BOARD_SIZE || by < 0 || by >= BOARD_SIZE)
        return false;

    // Reject clicks too far from the actual intersection point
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

int main() {
    sf::RenderWindow window(sf::VideoMode(WINDOW_SIZE, WINDOW_SIZE), "Gomoku");
    Rules board;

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
                !gameOver) {

                int bx, by;
                if (pixelToBoard(event.mouseButton.x, event.mouseButton.y, bx, by)) {

                    Cell mover = board.getplayer();
                    int capturesBefore = board.getCaptureStones(mover);

                    if (!board.placeStone(bx, by)) {
                        statusMessage = "Illegal move (occupied or out of bounds)";
                    } else {
                        board.checkCapture(bx, by, mover);

                        bool captured = (board.getCaptureStones(mover) != capturesBefore);

                        if (board.isDoubleThree(bx, by, mover) && !captured) {
                            board.undoStone(bx, by);
                            statusMessage = "Illegal move (double-three)";
                        } else {
                            Cell nextPlayer = board.getplayer();

                            if (board.checkWin(bx, by, mover)) {
                                statusMessage = (mover == BLACK ? "Black" : std::string("White")) + " wins!";
                                gameOver = true;
                            } else if (board.checkCapture(bx, by, mover)) {
                                statusMessage = (mover == BLACK ? "Black" : std::string("White")) + " wins by capture!";
                                gameOver = true;
                            } else {
                                statusMessage = (nextPlayer == BLACK ? "Black's turn" : "White's turn");
                            }
                        }
                    }
                }
            }
        }

        if (statusMessage != lastDisplayedMessage) {
            window.setTitle("Gomoku - " + statusMessage);
            lastDisplayedMessage = statusMessage;
        }

        window.clear(sf::Color(220, 179, 92));
        drawGrid(window);
        drawStones(window, board);
        window.display();
    }

    return 0;
}