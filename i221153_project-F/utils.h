#pragma once
/* PROGRAMMING FUNDAMENTAL'S PROJECT FOR FALL 2022 BS(CS)
 * This header contains the global/common variables of the project.
 * You don't really need to change anything.
 * TIP: After completing your project, you can make changes for aesthetics.
 * */

//---Title: PF-Project, Fall-2022 for BS(CS)---//
const char title[] = "PF-Project, Fall-2022";

//---Height and Width of the Actual Interactive Game---//
const int M = 20;   //Number of rows for a piece to cover on the screen (not the entire screen) = 20
const int N = 10;   //Number of columns for a piece to cover on the screen (not the entire screen) = 10

//---The Actual Interactive Game Grid - Built Over (MxN)---//
int gameGrid[M][N] = {0};

//---Tracks non-interactive (locked) rows---//
bool rowLocked[M] = {false};

//---To Hold the Coordinates of the Piece---//
int point_1[4][2], point_2[4][2];

//---Helper to check collision of arbitrary coordinates---//
bool checkCollision(int coords[4][2]) {
    for (int i = 0; i < 4; i++) {
        // If coordinate is negative in Y, it is at the top/above screen, which is fine
        if (coords[i][0] < 0 || coords[i][0] >= N || coords[i][1] >= M)
            return true; // Collision with boundary
        if (coords[i][1] >= 0 && gameGrid[coords[i][1]][coords[i][0]])
            return true; // Collision with a placed block
    }
    return false; // No collision
}

//---Check Uncertain Conditions for point_1---//
bool anamoly(){
    for (int i=0;i<4;i++) {
        if (point_1[i][0]<0 || point_1[i][0]>=N || point_1[i][1]>=M)
            return 0;
        if (point_1[i][1]>=0 && gameGrid[point_1[i][1]][point_1[i][0]])
            return 0;
    }
    return 1;
};
