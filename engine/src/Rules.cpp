#include "../include/Rules.hpp"
#include <algorithm>

Rules::Rules(){
	currentPlayer = BLACK;
	lastX = -1;
	lastY = -1;
	capturedStonesP1 = 0;
	capturedStonesP2 = 0;
	for(int i = 0; i < size; i++){
		for (int j = 0; j < size; j++){
			grid[i][j] = EMPTY;
		}
	}
}

Rules::~Rules(){}

int Rules::getBoardSize() const{
	return size;
}

void Rules::printBoard() const {
    printf("    +");
    for (int i = 0; i < size; i++)
        printf("--");
    printf("+\n");
    printf("    |");
    for (int i = 0; i < size; i++)
        printf(" %d", i);
    printf(" |\n");
    printf("    +");
    for (int i = 0; i < size; i++)
        printf("--");
    printf("+\n");
    for (int j = 0; j < size; j++) {
        printf("%2d   |", j);
        for (int i = 0; i < size; i++) {
            if (getCell(i, j) == WHITE)
                printf(" W");
            else if (getCell(i, j) == BLACK)
                printf(" B");
            else
                printf(" .");
        }
        printf(" |\n");
    }

    printf("    +");
    for (int i = 0; i < size; i++)
        printf("--");
    printf("+\n");
}   

Cell Rules::getCell(int x, int y) const{
	if(isInside(x, y))
		return grid[x][y];
	return EMPTY;
}


Cell Rules::getplayer() const{
	return currentPlayer;
}

bool Rules::isInside(int x, int y) const{
	if (x < 0 || y < 0 || x >= size || y >= size)
			return false;
	return true;
}

bool Rules::isEmpty(int x, int y) const{
	if(grid[x][y] != EMPTY)
		return false;
	return true;
}

std::pair<int, int> Rules::getLastMove() const{
	return {lastX, lastY};
}

bool Rules::placeStone(int x, int y){
	if (isInside(x, y) && isEmpty(x, y)){
			grid[x][y] = currentPlayer;
			lastX = x;
			lastY = y;
			if (currentPlayer == BLACK)
				currentPlayer = WHITE;
			else
				currentPlayer = BLACK;
			return true;
	}
	return false;
}

void Rules::undoStone(int x, int y){
	if(isInside(x, y)){
		grid[x][y] = EMPTY;
		if (currentPlayer == BLACK)
				currentPlayer = WHITE;
			else
				currentPlayer = BLACK;
	}
}

int Rules::getCaptureStones(Cell player) const{
	if (player == BLACK)
		return capturedStonesP1;
	return capturedStonesP2;
}

// 5 in a row

int Rules::countDirection(int x,int y, int dx, int dy, Cell player) const{
	int counter = 0;
	x +=dx;
	y +=dy;
	while (isInside(x,y) && getCell(x,y) == player){
		counter++;
		x += dx;
		y += dy;
	}
	return counter;
}

bool Rules::checkWin(int x, int y, Cell player) const{
	std::pair<int, int> directions[4] = {{0, 1},{1, 0}, {1, 1}, {1, -1}};
	std::vector<std::pair<int, int>> winningLine = {};
	std::vector<std::pair<int, int>> oposetDirec = {};
	int counter1 = 0, counter2 = 0, total = 0;
	for (int i = 0; i < 4; i++){
		counter1 = countDirection(x, y ,directions[i].first, directions[i].second, player);
		counter2 = countDirection(x, y , -directions[i].first, -directions[i].second, player);
		total = 1 + counter1 + counter2;
		if (total >= 5)
		{
			// set player as winer if the opponent dosn´t capture 
			int takeForward = std::min(counter1, 4);
			int takeBackward = 4 - takeForward;
			winningLine = collectWinningLine(x, y , directions[i].first, directions[i].second, player, takeForward);
			oposetDirec = collectWinningLine(x, y , -directions[i].first, -directions[i].second, player, takeBackward);
			winningLine.insert(winningLine.end(), oposetDirec.begin(), oposetDirec.end());
			winningLine.push_back({x, y});
			bool breakable = false;
			for (const auto& item : winningLine) {
				if (isVulnerableToCapture(item.first, item.second, player)){
					breakable = true;
					break;
				}
			}
			if (!breakable)
				return true;
		}
	}
	return false;
}

// Endgame Capture

std::vector<std::pair<int, int>> Rules::collectWinningLine(int x, int y, int dx, int dy, Cell player, int limit) const{
	std::vector<std::pair<int, int>> Line = {};
	x +=dx;
	y +=dy;
	while (isInside(x,y) && getCell(x,y) == player && (int)Line.size() < limit){
		Line.push_back({x, y});
		x += dx;
		y += dy;
	}
	return Line;
}

bool Rules::isVulnerableToCapture(int x, int y, Cell player) const{
	std::pair<int, int> directions[4] = {{0, 1},{1, 0}, {1, 1}, {1, -1}};
	for (int i = 0; i < 4; i++){
		if(checkVulnerableDirection(x, y, directions[i].first, directions[i].second, player))
			return true;
		if(checkVulnerableDirection(x, y, -directions[i].first, -directions[i].second, player))
			return true;
	}
	return false;
}

bool  Rules::checkVulnerableDirection(int x, int y, int dx, int dy, Cell player) const{
	Cell opponent = (player == BLACK) ? WHITE : BLACK;
	Cell pairPartner = getCell(x + dx, y + dy);
	Cell flankA = getCell(x - dx, y - dy);
	Cell flankB = getCell(x + 2*dx, y + 2*dy);
	if(pairPartner == player && ((flankA == opponent && flankB == EMPTY) ||
	 ( flankA == EMPTY && flankB == opponent)))
		return true;
	return false;
}


// Capture

void Rules::capture(int x, int y, int dx, int dy, Cell player) {
	Cell opponent = (player == BLACK) ? WHITE : BLACK;
	x += dx;
	y += dy;
	if(getCell(x, y) == opponent){
		x += dx;
		y += dy;
		if(getCell(x, y) == opponent && getCell(x+dx, y+dy) == player)
		{
			printf("CAPTURE TRIGGERED at (%d,%d)-(%d,%d)\n", x-dx, y-dy, x, y);
			grid[x-dx][y-dy] = EMPTY;
			grid[x][y] = EMPTY;
			if(player == BLACK)
				capturedStonesP1 +=2;
			else
				capturedStonesP2 +=2;
		}
	}
}

bool Rules::checkCapture(int x, int y, Cell player) {
	std::pair<int, int> directions[4] = {{0, 1},{1, 0}, {1, 1}, {1, -1}};
	for (int i = 0; i < 4; i++){
		capture(x, y, directions[i].first, directions[i].second, player);
		capture(x, y, -directions[i].first, -directions[i].second, player);
		if(player == BLACK && capturedStonesP1 >= 10)
			return true;
		else if(player == WHITE && capturedStonesP2 >= 10)
			return true;
	}
	return false;
}


//  double free-three


std::vector<std::string> Rules::buildStrip(int x, int y, int dx, int dy, Cell player) const {
    std::vector<std::string> strip(9);
    int i = 0;
	for (int k = -4; k <= 4; k++) {
        if (isInside(x + k*dx, y + k*dy) && getCell(x + k * dx, y + k * dy) == player)
            strip[i] = "X";
        else if (isInside(x + k*dx, y + k*dy) && getCell(x + k * dx, y + k * dy) == EMPTY)
            strip[i] = "E";
        else 
            strip[i] = "B"; // opponent or Blocked
		i++;
    }
    return strip;
}

bool Rules::stripHasFreeThree(std::vector<std::string> strip) const {
    std::vector<std::vector<std::string>> templates = {
        {"E", "X", "X", "X", "E"},      // contiguous
        {"E", "X", "X", "E", "X", "E"}, // gapped
        {"E", "X", "E", "X", "X", "E"} //gapped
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
    std::vector<std::string> strip;
    std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
	int counter = 0;
    for (int i = 0; i < 4; i++) {
        strip = buildStrip(x, y, directions[i].first, directions[i].second, player);
        if (stripHasFreeThree(strip))
			counter++;
    }
    if (counter >= 2)
		return true;
	return false;
}

int Rules::getMaxAlignment(int x, int y, Cell player) const{
	std::pair<int, int> directions[4] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
	int lenght = 0;
	for (int i = 0; i < 4; i++){
		int total = 1 + countDirection(x, y, directions[i].first, directions[i].second, player) + 
				countDirection(x, y, -directions[i].first, -directions[i].second, player);
		if (total > lenght)
			lenght = total;
	}
	return lenght;
}