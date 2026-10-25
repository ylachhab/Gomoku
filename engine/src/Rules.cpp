#include "../include/Rules.hpp"
#include <algorithm>
#include <cstdio>
#include <random>


namespace {
struct ZobristTable {
    uint64_t stone[19][19][3];   // [x][y][color]
    uint64_t cap[3][16];         // [color][captured stones]
    uint64_t side;               // set when White is to play

    ZobristTable() {
        std::mt19937_64 rng(0x9E3779B97F4A7C15ULL);   // fixed seed: same numbers every run
        for (int x = 0; x < 19; x++)
            for (int y = 0; y < 19; y++)
                for (int c = 0; c < 3; c++)
                    stone[x][y][c] = rng();
        for (int c = 0; c < 3; c++)
            for (int n = 0; n < 16; n++)
                cap[c][n] = rng();
        side = rng();
    }
};
const ZobristTable zob;

int capIdx(int n) { return n > 15 ? 15 : n; }
}

 
Rules::Rules() {
    currentPlayer = BLACK;
    lastX = -1;
    lastY = -1;
    capturedStonesP1 = 0;
    capturedStonesP2 = 0;
    pendingWin = false;
    pendingWinner = EMPTY;
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            grid[i][j] = EMPTY;
        }
    }
    recomputeHash();
}

 
Rules::~Rules() {}
 
int Rules::getBoardSize() const { return size; }
 
Cell Rules::getCell(int x, int y) const {
    if (isInside(x, y))
        return grid[x][y];
    return EMPTY;
}
 
Cell Rules::getplayer() const { return currentPlayer; }
 
bool Rules::isInside(int x, int y) const {
    return (x >= 0 && y >= 0 && x < size && y < size);
}
 
bool Rules::isEmpty(int x, int y) const {
    return grid[x][y] == EMPTY;
}
 
const std::vector<std::pair<int, int>>& Rules::getLastCaptured() const {
    return lastCaptured;
}

std::pair<int, int> Rules::getLastMove() const {
    return {lastX, lastY};
}
 
const std::vector<std::pair<int, int>>& Rules::getPlacedStones() const {
    return placedStones;
}
 
bool Rules::placeStone(int x, int y) {
    if (isInside(x, y) && isEmpty(x, y)) {
        grid[x][y] = currentPlayer;
        lastX = x;
        lastY = y;
        placedStones.push_back({x, y});
        currentPlayer = (currentPlayer == BLACK) ? WHITE : BLACK;
        return true;
    }
    return false;
}
 
void Rules::undoStone(int x, int y) {
    if (isInside(x, y)) {
        grid[x][y] = EMPTY;
        for (int i = (int)placedStones.size() - 1; i >= 0; i--) {
            if (placedStones[i] == std::make_pair(x, y)) {
                placedStones.erase(placedStones.begin() + i);
                break;
            }
        }
        currentPlayer = (currentPlayer == BLACK) ? WHITE : BLACK;
    }
}

int Rules::getCaptureStones(Cell player) const {
    return (player == BLACK) ? capturedStonesP1 : capturedStonesP2;
}
 
int Rules::countDirection(int x, int y, int dx, int dy, Cell player) const {
    int counter = 0;
    x += dx;
    y += dy;
    while (isInside(x, y) && getCell(x, y) == player) {
        counter++;
        x += dx;
        y += dy;
    }
    return counter;
}
 
std::vector<std::pair<int, int>> Rules::collectWinningLine(int x, int y, int dx, int dy, Cell player, int limit) const {
    std::vector<std::pair<int, int>> Line;
    x += dx;
    y += dy;
    while (isInside(x, y) && getCell(x, y) == player && (int)Line.size() < limit) {
        Line.push_back({x, y});
        x += dx;
        y += dy;
    }
    return Line;
}

Cell Rules::getPendingWinner() const {
    return pendingWinner;
}

bool Rules::hasPendingWin() const {
    return pendingWin;
}
 
bool Rules::checkVulnerableDirection(int x, int y, int dx, int dy, Cell player) const {
    // No pair in this direction: most calls stop here.
    if (getCell(x + dx, y + dy) != player)
        return false;

    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    int ax = x - dx, ay = y - dy;
    int bx = x + 2 * dx, by = y + 2 * dy;
    Cell flankA = getCell(ax, ay);
    Cell flankB = getCell(bx, by);

    // the empty flank must be on the board, or the opponent can't play there
    bool aEmpty = isInside(ax, ay) && flankA == EMPTY;
    bool bEmpty = isInside(bx, by) && flankB == EMPTY;

    return (flankA == opponent && bEmpty) || (aEmpty && flankB == opponent);
}
 
bool Rules::isVulnerableToCapture(int x, int y, Cell player) const {
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    for (int i = 0; i < 4; i++) {
        if (checkVulnerableDirection(x, y, directions[i].first, directions[i].second, player))
            return true;
        if (checkVulnerableDirection(x, y, -directions[i].first, -directions[i].second, player))
            return true;
    }
    return false;
}
 
bool Rules::checkWin(int x, int y, Cell player) {
    if (pendingWin && pendingWinner == player) {
        pendingWin = false;
        return true;
    }
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    bool hasBreakableFive = false;
    for (int i = 0; i < 4; i++) {
        int counter1 = countDirection(x, y, directions[i].first, directions[i].second, player);
        int counter2 = countDirection(x, y, -directions[i].first, -directions[i].second, player);
        int total = 1 + counter1 + counter2;
 
        if (total >= 5) {
            int takeForward = std::min(counter1, 4);
            int takeBackward = 4 - takeForward;
            auto winningLine = collectWinningLine(x, y, directions[i].first, directions[i].second, player, takeForward);
            auto oposetDirec = collectWinningLine(x, y, -directions[i].first, -directions[i].second, player, takeBackward);
            winningLine.insert(winningLine.end(), oposetDirec.begin(), oposetDirec.end());
            winningLine.push_back({x, y});
 
            bool breakable = (getCaptureStones(opponent) >= 8) && hasVulnerablePair(player);
            for (const auto& item : winningLine) {
                if (isVulnerableToCapture(item.first, item.second, player)) {
                    breakable = true;
                    break;
                }
            }
 
            if (!breakable) {
                pendingWin = false;
                return true; 
            } else {
                hasBreakableFive = true;
            }
        }
    }
    if (hasBreakableFive) {
        pendingWin = true;
        pendingWinner = player;
        return false;
    }
    return false;
}

// Same test as checkWin, but it only reads the board: no pendingWin change (used by the search).
bool Rules::hasUnbreakableFive(int x, int y, Cell player) const {
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    for (int i = 0; i < 4; i++) {
        int counter1 = countDirection(x, y, directions[i].first, directions[i].second, player);
        int counter2 = countDirection(x, y, -directions[i].first, -directions[i].second, player);
        if (1 + counter1 + counter2 < 5)
            continue;

        int takeForward = std::min(counter1, 4);
        int takeBackward = 4 - takeForward;
        auto line = collectWinningLine(x, y, directions[i].first, directions[i].second, player, takeForward);
        auto back = collectWinningLine(x, y, -directions[i].first, -directions[i].second, player, takeBackward);
        line.insert(line.end(), back.begin(), back.end());
        line.push_back({x, y});

        bool breakable = (getCaptureStones(opponent) >= 8) && hasVulnerablePair(player);
        for (const auto& item : line) {
            if (isVulnerableToCapture(item.first, item.second, player)) {
                breakable = true;
                break;
            }
        }
        if (!breakable)
            return true;
    }
    return false;
}

// How many pairs would 'player' capture by playing on the empty cell (x, y). Read only.
int Rules::capturePairsAt(int x, int y, Cell player) const {
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    int count = 0;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0)
                continue;
            if (getCell(x + dx, y + dy) == opponent &&
                getCell(x + 2 * dx, y + 2 * dy) == opponent &&
                getCell(x + 3 * dx, y + 3 * dy) == player)
                count++;
        }
    }
    return count;
}

bool Rules::wouldCapture(int x, int y, Cell player) const {
    return capturePairsAt(x, y, player) > 0;
}

// Is there a line of 5 or more stones of this player anywhere on the board?
bool Rules::hasFiveOnBoard(Cell player) const {
    static const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    for (const auto& s : placedStones) {
        if (grid[s.first][s.second] != player)
            continue;
        for (int i = 0; i < 4; i++) {
            int px = s.first - dirs[i][0];
            int py = s.second - dirs[i][1];
            if (isInside(px, py) && grid[px][py] == player)
                continue;                  // not the start of the line: it is counted from its start
            if (1 + countDirection(s.first, s.second, dirs[i][0], dirs[i][1], player) >= 5)
                return true;
        }
    }
    return false;
}

void Rules::capture(int x, int y, int dx, int dy, Cell player,
                    std::vector<std::pair<int, int>>* captured) {
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    x += dx;
    y += dy;
    if (getCell(x, y) == opponent) {
        x += dx;
        y += dy;
        if (getCell(x, y) == opponent && getCell(x + dx, y + dy) == player) {
            int firstX = x - dx;
            int firstY = y - dy;
            grid[firstX][firstY] = EMPTY;
            grid[x][y] = EMPTY;
            lastCaptured.push_back({x - dx, y - dy});
            lastCaptured.push_back({x, y});
 
            auto it = std::find(placedStones.begin(), placedStones.end(),
                                std::make_pair(firstX, firstY));
            if (it != placedStones.end())
                placedStones.erase(it);
            it = std::find(placedStones.begin(), placedStones.end(),
                        std::make_pair(x, y));
            if (it != placedStones.end())
                placedStones.erase(it);

            if (captured) {
                captured->push_back({firstX, firstY});
                captured->push_back({x, y});
            }
            if (player == BLACK)
                capturedStonesP1 += 2;
            else
                capturedStonesP2 += 2;
            // if (pendingWin && pendingWinner == opponent) {
            //     pendingWin = false;
            //     pendingWinner = EMPTY;
            // }
        }
    }
}
 
bool Rules::checkCapture(int x, int y, Cell player,
                    std::vector<std::pair<int, int>>* captured) {
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    for (int i = 0; i < 4; i++) {
        capture(x, y, directions[i].first, directions[i].second, player, captured);
        capture(x, y, -directions[i].first, -directions[i].second, player, captured);
        if (player == BLACK && capturedStonesP1 >= 10)
            return true;
        else if (player == WHITE && capturedStonesP2 >= 10)
            return true;
    }
    return false;
}
 
void Rules::buildStrip(int x, int y, int dx, int dy, Cell player, char strip[9]) const {
    for (int k = -4; k <= 4; k++) {
        int cx = x + k * dx;
        int cy = y + k * dy;
        char c;
        if (k == 0)
            c = 'X';                       // virtual stone placement
        else if (!isInside(cx, cy))
            c = 'B';
        else {
            Cell v = grid[cx][cy];
            c = (v == player) ? 'X' : (v == EMPTY ? 'E' : 'B');
        }
        strip[k + 4] = c;
    }
}
 
bool Rules::stripHasFreeThree(const char strip[9]) const {
    struct Pattern { const char* p; int len; };
    static const Pattern patterns[4] = {
        {"EEXXXE", 6},     // three, with room on the left for an open four
        {"EXXXEE", 6},     // three, with room on the right for an open four
        {"EXXEXE", 6},     // broken three
        {"EXEXXE", 6}      // broken three
    };
    for (const auto& pat : patterns) {
        for (int i = 0; i <= 9 - pat.len; ++i) {
            int center = 4 - i;                    // where the placed stone falls inside the pattern
            if (center < 0 || center >= pat.len)
                continue;
            bool matches = true;
            for (int j = 0; j < pat.len; ++j) {
                if (pat.p[j] != strip[i + j]) {
                    matches = false;
                    break;
                }
            }
            if (matches && pat.p[center] == 'X')
                return true;
        }
    }
    return false;
}
bool Rules::isDoubleThree(int x, int y, Cell player) const {
    static const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    int counter = 0;
    for (int i = 0; i < 4; i++) {
        char strip[9];
        buildStrip(x, y, dirs[i][0], dirs[i][1], player, strip);

        int stones = 0;                    // a three needs at least 3 'X' (virtual stone included)
        for (int k = 0; k < 9; k++)
            if (strip[k] == 'X')
                stones++;
        if (stones < 3)
            continue;

        if (stripHasFreeThree(strip)) {
            counter++;
            if (counter >= 2)
                return true;
        }
    }
    return false;
}
 
int Rules::getMaxAlignment(int x, int y, Cell player) const {
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    int lenght = 0;
    for (int i = 0; i < 4; i++) {
        int total = 1 + countDirection(x, y, directions[i].first, directions[i].second, player) + 
                    countDirection(x, y, -directions[i].first, -directions[i].second, player);
        if (total > lenght)
            lenght = total;
    }
    return lenght;
}
 
int Rules::getFreedom(int x, int y, int dx, int dy, int forwardCount, int backwardCount, Cell player, int length) const {
    (void)player;
    if (length >= 5) {
        return 100000;
    }
    int endX = x + dx * (forwardCount + 1);
    int endY = y + dy * (forwardCount + 1);
 
    int backX = x - dx * (backwardCount + 1);
    int backY = y - dy * (backwardCount + 1);
 
    bool forwardOpen = isInside(endX, endY) && getCell(endX, endY) == EMPTY;
    bool backwardOpen = isInside(backX, backY) && getCell(backX, backY) == EMPTY;
 
    if (forwardOpen && backwardOpen) {
        if (length == 4)
            return 5000;
        else if (length == 3)
            return 500;
        else
            return 50;
    }
    if (forwardOpen || backwardOpen) {
        if (length == 4)
            return 1000;
        else if (length == 3)
            return 100;
        else
            return 10;
    }
    return 10; 
}
 
bool Rules::hasSpaceForFive(int x, int y, int dx, int dy, Cell player, int length) const {
    (void)length;
    int needed = 4; 

    int forwardSpace = 0;
    int cx = x + dx, cy = y + dy;
    while (forwardSpace < needed && isInside(cx, cy) &&
           (getCell(cx, cy) == player || getCell(cx, cy) == EMPTY)) {
        forwardSpace++;
        cx += dx;
        cy += dy;
    }

    if (forwardSpace >= needed)
        return true;

    int remaining = needed - forwardSpace;
    int backwardSpace = 0;
    cx = x - dx; cy = y - dy;
    while (backwardSpace < remaining && isInside(cx, cy) &&
           (getCell(cx, cy) == player || getCell(cx, cy) == EMPTY)) {
        backwardSpace++;
        cx -= dx;
        cy -= dy;
    }

    return (forwardSpace + backwardSpace) >= needed;
}
MoveResult Rules::applyMove(int x, int y) {
    Cell mover = currentPlayer;
    Cell opponent = (mover == BLACK) ? WHITE : BLACK;
    int capturesBefore = getCaptureStones(mover);
    int prevLastX = lastX;
    int prevLastY = lastY;

    lastCaptured.clear();
    if (!placeStone(x, y))
        return MOVE_OCCUPIED;

    bool captureWin = checkCapture(x, y, mover);
    bool captured = (getCaptureStones(mover) != capturesBefore);

    if (isDoubleThree(x, y, mover) && !captured) {
        undoStone(x, y);
        lastX = prevLastX;      // the refused stone must not count as the last move
        lastY = prevLastY;
        return MOVE_DOUBLE_THREE;
    }

    if (captureWin)                                   // 10 captured stones end the game at once
        return MOVE_WIN_CAPTURE;

    // The opponent has a pending five: was it broken by this move?
    if (pendingWin && pendingWinner == opponent) {
        pendingWin = false;
        if (hasFiveOnBoard(opponent))
            return MOVE_WIN_ALIGNMENT_CONFERM;        // pendingWinner stays: the GUI reads it
        pendingWinner = EMPTY;                        // the five is gone: the game goes on
    }

    if (checkWin(x, y, mover))
        return MOVE_WIN_ALIGNMENT;
    return MOVE_OK;
}

MoveRecord Rules::playMove(int x, int y) {
    MoveRecord rec;
    rec.x = x;
    rec.y = y;
    rec.prevPendingWin = pendingWin;
    rec.prevPendingWinner = pendingWinner;
    rec.prevLastX = lastX;
    rec.prevLastY = lastY;
    rec.prevHash = hash;

    Cell mover = currentPlayer;
    Cell opponent = (mover == BLACK) ? WHITE : BLACK;
    int capsBefore = getCaptureStones(mover);

    placeStone(x, y);
    checkCapture(x, y, mover, &rec.captured);

    hash ^= zob.stone[x][y][mover];                       // the new stone
    for (const auto& s : rec.captured)
        hash ^= zob.stone[s.first][s.second][opponent];   // removed stones
    hash ^= zob.cap[mover][capIdx(capsBefore)]
          ^ zob.cap[mover][capIdx(getCaptureStones(mover))];
    hash ^= zob.side;                               // other player to move
    return rec;
}

void Rules::undoMove(const MoveRecord& rec) {
    undoStone(rec.x, rec.y);
    Cell mover = currentPlayer;
    Cell opponent = (mover == BLACK) ? WHITE : BLACK;

    for (const auto& s : rec.captured) {
        grid[s.first][s.second] = opponent;
        placedStones.push_back(s);
    }

    if (mover == BLACK)
        capturedStonesP1 -= (int)rec.captured.size();
    else
        capturedStonesP2 -= (int)rec.captured.size();

    pendingWin = rec.prevPendingWin;
    pendingWinner = rec.prevPendingWinner;
    lastX = rec.prevLastX;
    lastY = rec.prevLastY;
    hash = rec.prevHash;
}

uint64_t Rules::getHash() const { return hash; }

// Builds the hash from scratch. Used once per AI move, and to check the incremental update.
void Rules::recomputeHash() {
    hash = 0;
    for (int x = 0; x < size; x++)
        for (int y = 0; y < size; y++)
            if (grid[x][y] != EMPTY)
                hash ^= zob.stone[x][y][grid[x][y]];
    hash ^= zob.cap[BLACK][capIdx(capturedStonesP1)];
    hash ^= zob.cap[WHITE][capIdx(capturedStonesP2)];
    if (currentPlayer == WHITE)
        hash ^= zob.side;
}

// Does this player have at least one pair that the opponent can capture right now?
bool Rules::hasVulnerablePair(Cell player) const {
    for (const auto& s : placedStones)
        if (grid[s.first][s.second] == player &&
            isVulnerableToCapture(s.first, s.second, player))
            return true;
    return false;
}

void Rules::reset() {
    currentPlayer = BLACK;
    lastX = -1;
    lastY = -1;
    capturedStonesP1 = 0;
    capturedStonesP2 = 0;
    pendingWin = false;
    pendingWinner = EMPTY;
    placedStones.clear();
    for (int i = 0; i < size; i++)
        for (int j = 0; j < size; j++)
            grid[i][j] = EMPTY;
}