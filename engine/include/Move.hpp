#ifndef MOVE_HPP
#define MOVE_HPP

enum class CellOrder
{
    Win,     //1
    Block,   //2
    OpenFour,//3
    Four,    //4
    Capture, //5
    Three,   //6
    Nearby,  //7
    Empty    
};

struct Move {
    int row;
    int column;
    CellOrder order;
    int quietScore = 0; // Ordering hint for Nearby moves, not a minimax score.
};

#endif // MOVE_HPP
