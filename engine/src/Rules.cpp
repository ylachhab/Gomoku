#include "../include/Rules.hpp"
#include <algorithm>
#include <cstdio>
 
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
 
std::pair<int, int> Rules::getLastMove() const {
    return {lastX, lastY};
}
 
const std::vector<std::pair<int, int>>& Rules::getPlacedStones() const {
    return placedStones;
}

const std::vector<std::pair<int, int>>& Rules::getLastCaptured() const {
    return lastCaptured;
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
 
bool Rules::checkVulnerableDirection(int x, int y, int dx, int dy, Cell player) const {
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    Cell pairPartner = getCell(x + dx, y + dy);
    Cell flankA = getCell(x - dx, y - dy);
    Cell flankB = getCell(x + 2*dx, y + 2*dy);
    if (pairPartner == player && ((flankA == opponent && flankB == EMPTY) || (flankA == EMPTY && flankB == opponent)))
        return true;
    return false;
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
 
            bool breakable = false;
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
 
bool Rules::wouldCapture(int x, int y, Cell player) const {
    Cell opponent = (player == BLACK) ? WHITE : BLACK;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0)
                continue;
            if (getCell(x + dx, y + dy) == opponent &&
                getCell(x + 2 * dx, y + 2 * dy) == opponent &&
                getCell(x + 3 * dx, y + 3 * dy) == player)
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
            if (pendingWin && pendingWinner == opponent) {
                pendingWin = false;
                pendingWinner = EMPTY;
            }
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
 
std::vector<std::string> Rules::buildStrip(int x, int y, int dx, int dy, Cell player) const {
    std::vector<std::string> strip(9);
    int i = 0;
    for (int k = -4; k <= 4; k++) {
        int cx = x + k * dx;
        int cy = y + k * dy;
        if (k == 0) {
            strip[i] = "X"; // Virtual stone placement
        } else if (isInside(cx, cy) && getCell(cx, cy) == player) {
            strip[i] = "X";
        } else if (isInside(cx, cy) && getCell(cx, cy) == EMPTY) {
            strip[i] = "E";
        } else {
            strip[i] = "B";
        }
        i++;
    }
    return strip;
}
 
bool Rules::stripHasFreeThree(std::vector<std::string> strip) const {
    std::vector<std::vector<std::string>> templates = {
        {"E", "X", "X", "X", "E"},
        {"E", "X", "X", "E", "X", "E"},
        {"E", "X", "E", "X", "X", "E"}
    };
    for (const auto& item : templates) {
        int patternSize = item.size();
        int stripSize = static_cast<int>(strip.size());
        for (int i = 0; i <= stripSize - patternSize; ++i) {
            bool matches = std::equal(item.begin(), item.end(), strip.begin() + i);
            if (matches && item[4 - i] == "X")
                return true;
        }
    }
    return false;
}
 
bool Rules::isDoubleThree(int x, int y, Cell player) const {
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    int counter = 0;
    for (int i = 0; i < 4; i++) {
        auto strip = buildStrip(x, y, directions[i].first, directions[i].second, player);
        if (stripHasFreeThree(strip))
            counter++;
    }
    return (counter >= 2);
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
 
    bool forwardOpen = (getCell(endX, endY) == EMPTY);
    bool backwardOpen = (getCell(backX, backY) == EMPTY);
 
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
 
bool Rules::hasSpaceForFive(int x, int y, int dx, int dy, Cell player, int length) const{
    (void)length;
	int forwardSpace = 0;
	int backwardSpace = 0;
	int cx = x + dx, cy = y + dy;
	while (isInside(cx, cy) && (getCell(cx, cy) == player || getCell(cx, cy) == EMPTY)) {
		forwardSpace++;
		cx += dx;
		cy += dy;
	}
	cx = x - dx, cy = y - dy;
	while (isInside(cx, cy) && (getCell(cx, cy) == player || getCell(cx, cy) == EMPTY)) {
		backwardSpace++;
		cx -= dx;
		cy -= dy;
	}
	int totalSpace = 1 + forwardSpace + backwardSpace;
	if(totalSpace >= 5)
		return true;
	return false;
}

MoveResult Rules::applyMove(int x, int y) {
    Cell mover = currentPlayer;
    int capturesBefore = getCaptureStones(mover);

    lastCaptured.clear();
    if (!placeStone(x, y))
        return MOVE_OCCUPIED;

    bool captureWin = checkCapture(x, y, mover);
    bool captured = (getCaptureStones(mover) != capturesBefore);

    if (isDoubleThree(x, y, mover) && !captured) {
        undoStone(x, y);
        return MOVE_DOUBLE_THREE;
    }

    Cell opponent = (mover == BLACK) ? WHITE : BLACK;
    if (pendingWin && pendingWinner == opponent) {
        pendingWin = false;
        return MOVE_WIN_ALIGNMENT_CONFERM;
    }

    if (checkWin(x, y, mover))
        return MOVE_WIN_ALIGNMENT;
    if (captureWin)
        return MOVE_WIN_CAPTURE;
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

    Cell mover = currentPlayer;
    placeStone(x, y);
    checkCapture(x, y, mover, &rec.captured);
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
