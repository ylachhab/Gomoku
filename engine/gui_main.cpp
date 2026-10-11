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

// How many moves ahead the AI looks. Kept small for now, since the
// search isn't optimized yet (no incremental heuristic, no forced-win
// shortcut). Raise this once things are confirmed working.
const int AI_SEARCH_DEPTH = 4;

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

// Runs the AI's root-level move selection: tries every candidate for
// aiColor, scores the resulting position with minimax, and returns the
// coordinate with the best score.
std::pair<int, int> findBestAIMove(AI &ai, Rules &board, Cell aiColor, int depth) {
    auto candidates = ai.selectCandidates(aiColor);

    int bestScore = -1000000;
    std::pair<int, int> bestMove = {-1, -1};
    int alpha = -1000000, beta = 1000000;

    for (const auto &m : candidates) {
        board.placeStone(m.x, m.y);
        int score = ai.minimax(depth - 1, alpha, beta, false); // opponent replies next
        board.undoStone(m.x, m.y);

        if (score > bestScore) {
            bestScore = score;
            bestMove = {m.x, m.y};
        }
        if (score > alpha)
            alpha = score;
    }
    return bestMove;
}

// Shared legality + outcome pipeline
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
        statusMessage = (mover == BLACK ? "Black" : std::string("White")) + " wins!";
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

    // Human plays Black (moves first). AI plays White.
    Cell aiColor = WHITE;
    AI ai(board, aiColor);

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

        // Draw before AI thinking block so the human's stone displays instantly
        if (!gameOver && board.getplayer() == WHITE) {
            window.setTitle("Gomoku vs AI - AI thinking...");
        }
        window.clear(sf::Color(220, 179, 92));
        drawGrid(window);
        drawStones(window, board);
        window.display();

        // If it's the AI's turn, calculate the move and track duration using chrono
        if (!gameOver && board.getplayer() == WHITE) {
            auto start = std::chrono::steady_clock::now();
            auto move = findBestAIMove(ai, board, aiColor, AI_SEARCH_DEPTH);
            auto end = std::chrono::steady_clock::now();
            double seconds = std::chrono::duration<double>(end - start).count();

            // Print execution duration directly to terminal to verify performance budget
            printf("AI picked (%d, %d) in %.3f seconds\n", move.first, move.second, seconds);

            if (move.first != -1) {
                applyMove(board, move.first, move.second, aiColor, gameOver, statusMessage);
                
                // Optional: append time to window status message
                char timeBuffer[64];
                std::snprintf(timeBuffer, sizeof(timeBuffer), " (%.3fs)", seconds);
                statusMessage += timeBuffer;
            } else {
                statusMessage = "AI found no candidate move!";
            }
        }

        if (statusMessage != lastDisplayedMessage) {
            window.setTitle("Gomoku vs AI - " + statusMessage);
            lastDisplayedMessage = statusMessage;
        }

        window.clear(sf::Color(220, 179, 92));
        drawGrid(window);
        drawStones(window, board);
        window.display();
    }

    return 0;
}