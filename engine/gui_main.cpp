#include <SFML/Graphics.hpp>
#include "include/Rules.hpp"
#include <iostream>
#include <cmath>

const int BOARD_SIZE = 19;
const int CELL_SIZE = 40;
const int MARGIN = 40;
const int WINDOW_SIZE = MARGIN * 2 + CELL_SIZE * (BOARD_SIZE - 1);
const float STONE_RADIUS = 16.f;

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

int main() {
    sf::RenderWindow window(sf::VideoMode(WINDOW_SIZE, WINDOW_SIZE), "Gomoku");
    Rules board;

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
                !gameOver) {

                int bx, by;
                if (pixelToBoard(event.mouseButton.x, event.mouseButton.y, bx, by)) {
                    Cell mover = board.getplayer();
                    MoveResult result = board.applyMove(bx, by);

                    std::string playerName = (mover == BLACK) ? "Black" : "White";

                    switch (result) {
                        case MOVE_OCCUPIED:
                            statusMessage = "Illegal move (occupied or out of bounds)";
                            break;
                        case MOVE_DOUBLE_THREE:
                            statusMessage = "Illegal move (double-three)";
                            break;
                        case MOVE_WIN_ALIGNMENT:
                            statusMessage = playerName + " wins by alignment!";
                            gameOver = true;
                            break;
                        case MOVE_WIN_CAPTURE:
                            statusMessage = playerName + " wins by capture!";
                            gameOver = true;
                            break;
                        case MOVE_WIN_ALIGNMENT_CONFERM: {
                            std::string winner = (board.getPendingWinner() == BLACK) ? "Black" : "White";
                            statusMessage = winner + " wins by alignment!";
                            gameOver = true;
                            break;
                        }
                        default:
                            statusMessage = (board.getplayer() == BLACK) ? "Black's turn" : "White's turn";
                            break;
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