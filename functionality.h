#pragma once
#include <iostream>
#include <string>
#include <time.h>
#include "utils.h"
#include "pieces.h"

//---Global Game Variables---//
extern int colorNum;
int currentPieceType = 0;
int currentPieceColor = 1;
int nextPieceType = 0;
int nextColorNum = 1;

int heldPieceType = -1;
int heldColorNum = 0;
bool hasSwappedThisTurn = false;

bool isBomb = false;
int bombColor = 0;

int score = 0;
int linesCleared = 0;
int currentLevel = 1;
bool isGameOver = false;

float gameplayTimer = 0.0f;
float lockIntervalTimer = 300.0f; // 5 minutes (300 seconds)

//---Forward Declarations---//
void spawnPiece();
void triggerBombBlast(int r, int c);

//---Initialize Game State---//
void initGame() {
    score = 0;
    linesCleared = 0;
    gameplayTimer = 0.0f;
    lockIntervalTimer = 300.0f;
    isBomb = false;
    heldPieceType = -1;
    heldColorNum = 0;
    hasSwappedThisTurn = false;
    isGameOver = false;

    // Reset grid and locks
    for (int i = 0; i < M; i++) {
        rowLocked[i] = false;
        for (int j = 0; j < N; j++) {
            gameGrid[i][j] = 0;
        }
    }

    // Determine initial pieces
    if (currentLevel == 1) {
        currentPieceType = rand() % 4;
        nextPieceType = rand() % 4;
    } else {
        currentPieceType = rand() % 7;
        nextPieceType = rand() % 7;
    }
    currentPieceColor = 1 + rand() % 7;
    colorNum = currentPieceColor;
    nextColorNum = 1 + rand() % 7;

    // Spawn first piece at top center
    for (int i = 0; i < 4; i++) {
        point_1[i][0] = BLOCKS[currentPieceType][i] % 2 + N / 2 - 1;
        point_1[i][1] = BLOCKS[currentPieceType][i] / 2;
    }

    // If spawned in a collision, game over
    if (!anamoly()) {
        isGameOver = true;
    }
}

//---Spawn a New Piece---//
void spawnPiece() {
    static int pieceCounter = 0;
    pieceCounter++;

    hasSwappedThisTurn = false;

    // Spawn a bomb every 6th piece
    if (pieceCounter % 6 == 0) {
        isBomb = true;
        bombColor = 1 + rand() % 7;
        colorNum = bombColor;

        int startCol = rand() % N;
        for (int i = 0; i < 4; i++) {
            point_1[i][0] = startCol;
            point_1[i][1] = 0;
        }
    } else {
        isBomb = false;
        currentPieceType = nextPieceType;
        currentPieceColor = nextColorNum;
        colorNum = currentPieceColor;

        for (int i = 0; i < 4; i++) {
            point_1[i][0] = BLOCKS[currentPieceType][i] % 2 + N / 2 - 1;
            point_1[i][1] = BLOCKS[currentPieceType][i] / 2;
        }

        // Determine next piece based on Level
        if (currentLevel == 1) {
            nextPieceType = rand() % 4;
        } else {
            nextPieceType = rand() % 7;
        }
        nextColorNum = 1 + rand() % 7;
    }

    // Collision immediately on spawn triggers Game Over
    if (!anamoly()) {
        isGameOver = true;
    }
}

//---Piece Falling Logic---//
void fallingPiece(float& timer, float& delay) {
    if (timer > delay) {
        // Backup current position
        for (int i = 0; i < 4; i++) {
            point_2[i][0] = point_1[i][0];
            point_2[i][1] = point_1[i][1];
            point_1[i][1] += 1;
        }

        // Check if collision occurs
        if (!anamoly()) {
            if (isBomb) {
                // Find what column we hit and trigger bomb blast
                int bombCol = point_2[0][0];
                int bombRow = point_2[0][1];
                
                // Blast block directly below it (bombRow + 1) or itself
                int targetRow = bombRow + 1;
                if (targetRow < M && gameGrid[targetRow][bombCol] != 0) {
                    triggerBombBlast(targetRow, bombCol);
                } else if (bombRow < M && gameGrid[bombRow][bombCol] != 0) {
                    triggerBombBlast(bombRow, bombCol);
                }
                
                isBomb = false;
                spawnPiece();
            } else {
                // Place normal piece blocks
                bool placedSuccessfully = true;
                for (int i = 0; i < 4; i++) {
                    int r = point_2[i][1];
                    int c = point_2[i][0];
                    if (r >= 0 && r < M && c >= 0 && c < N) {
                        gameGrid[r][c] = colorNum;
                    } else {
                        placedSuccessfully = false;
                    }
                }

                if (!placedSuccessfully) {
                    isGameOver = true;
                    return;
                }

                spawnPiece();
            }
        }
        timer = 0;
    }
}

//---Bomb Explosion Rules---//
void triggerBombBlast(int r, int c) {
    if (r < 0 || r >= M || c < 0 || c >= N) return;
    int targetColor = gameGrid[r][c];
    if (targetColor == 0 || rowLocked[r]) return; // empty or locked row cannot be destroyed

    if (bombColor == targetColor) {
        // Match: destroy ALL blocks of targetColor in non-locked rows
        int destroyed = 0;
        for (int i = 0; i < M; i++) {
            if (rowLocked[i]) continue;
            for (int j = 0; j < N; j++) {
                if (gameGrid[i][j] == targetColor) {
                    gameGrid[i][j] = 0;
                    destroyed++;
                }
            }
        }
        score += destroyed * 5; // 5 points per destroyed block
    } else {
        // No match: destroy target block + up to 3 adjacent blocks (total 4)
        int destroyed = 0;
        gameGrid[r][c] = 0;
        destroyed++;

        int dx[] = {0, 0, -1, 1, -1, 1, -1, 1};
        int dy[] = {-1, 1, 0, 0, -1, -1, 1, 1};
        for (int k = 0; k < 8 && destroyed < 4; k++) {
            int ni = r + dy[k];
            int nj = c + dx[k];
            if (ni >= 0 && ni < M && nj >= 0 && nj < N) {
                if (gameGrid[ni][nj] != 0 && !rowLocked[ni]) {
                    gameGrid[ni][nj] = 0;
                    destroyed++;
                }
            }
        }
        score += destroyed * 5;
    }
}

//---Calculate Shadow Piece Position---//
void getShadow(int shadowCoords[4][2]) {
    for (int i = 0; i < 4; i++) {
        shadowCoords[i][0] = point_1[i][0];
        shadowCoords[i][1] = point_1[i][1];
    }

    while (true) {
        int tempCoords[4][2];
        for (int i = 0; i < 4; i++) {
            tempCoords[i][0] = shadowCoords[i][0];
            tempCoords[i][1] = shadowCoords[i][1] + 1;
        }

        if (checkCollision(tempCoords)) {
            break;
        }

        for (int i = 0; i < 4; i++) {
            shadowCoords[i][1] = tempCoords[i][1];
        }
    }
}

//---Hold Piece Feature---//
void holdPiece() {
    if (hasSwappedThisTurn || isBomb || isGameOver) return;

    if (heldPieceType == -1) {
        heldPieceType = currentPieceType;
        heldColorNum = colorNum;

        currentPieceType = nextPieceType;
        currentPieceColor = nextColorNum;
        colorNum = currentPieceColor;

        if (currentLevel == 1) {
            nextPieceType = rand() % 4;
        } else {
            nextPieceType = rand() % 7;
        }
        nextColorNum = 1 + rand() % 7;

        for (int i = 0; i < 4; i++) {
            point_1[i][0] = BLOCKS[currentPieceType][i] % 2 + N / 2 - 1;
            point_1[i][1] = BLOCKS[currentPieceType][i] / 2;
        }
    } else {
        int tempType = currentPieceType;
        int tempColor = colorNum;

        currentPieceType = heldPieceType;
        colorNum = heldColorNum;

        heldPieceType = tempType;
        heldColorNum = tempColor;

        for (int i = 0; i < 4; i++) {
            point_1[i][0] = BLOCKS[currentPieceType][i] % 2 + N / 2 - 1;
            point_1[i][1] = BLOCKS[currentPieceType][i] / 2;
        }
    }
    hasSwappedThisTurn = true;
}

//---Check and Clear Full Lines---//
void check_lines() {
    int bottomActive = M - 1;
    // Find bottom-most active row index
    while (bottomActive >= 0 && rowLocked[bottomActive]) {
        bottomActive--;
    }

    int clearedCount = 0;
    int k = bottomActive;

    for (int i = bottomActive; i >= 0; i--) {
        int count = 0;
        for (int j = 0; j < N; j++) {
            if (gameGrid[i][j] != 0) {
                count++;
            }
        }

        if (count < N) {
            // Keep the row, shift to k-th active position
            for (int j = 0; j < N; j++) {
                gameGrid[k][j] = gameGrid[i][j];
            }
            k--;
        } else {
            // Row is completely filled, clear it
            clearedCount++;
        }
    }

    // Zero out empty rows at the top of active gameplay zone
    while (k >= 0) {
        for (int j = 0; j < N; j++) {
            gameGrid[k][j] = 0;
        }
        k--;
    }

    // Award score with level multipliers
    if (clearedCount > 0) {
        linesCleared += clearedCount;
        int baseScore = 0;
        if (clearedCount == 1) baseScore = 10;
        else if (clearedCount == 2) baseScore = 30;
        else if (clearedCount == 3) baseScore = 60;
        else if (clearedCount >= 4) baseScore = 100;

        score += baseScore * currentLevel;
    }
}

//---Block Rotation with Wall-Kicks---//
void rot__(bool rotate) {
    if (!rotate || isBomb || isGameOver) return;
    if (currentPieceType == 6) return; // O piece does not rotate

    int temp[4][2];
    for (int i = 0; i < 4; i++) {
        temp[i][0] = point_1[i][0];
        temp[i][1] = point_1[i][1];
    }

    // Center of rotation
    int cx = temp[1][0];
    int cy = temp[1][1];

    for (int i = 0; i < 4; i++) {
        int x = temp[i][1] - cy;
        int y = temp[i][0] - cx;
        temp[i][0] = cx - x;
        temp[i][1] = cy + y;
    }

    // Try standard rotation position
    if (!checkCollision(temp)) {
        for (int i = 0; i < 4; i++) {
            point_1[i][0] = temp[i][0];
            point_1[i][1] = temp[i][1];
        }
        return;
    }

    // Wall-kick: try shifting left by 1
    int kickLeft[4][2];
    for (int i = 0; i < 4; i++) {
        kickLeft[i][0] = temp[i][0] - 1;
        kickLeft[i][1] = temp[i][1];
    }
    if (!checkCollision(kickLeft)) {
        for (int i = 0; i < 4; i++) {
            point_1[i][0] = kickLeft[i][0];
            point_1[i][1] = kickLeft[i][1];
        }
        return;
    }

    // Wall-kick: try shifting right by 1
    int kickRight[4][2];
    for (int i = 0; i < 4; i++) {
        kickRight[i][0] = temp[i][0] + 1;
        kickRight[i][1] = temp[i][1];
    }
    if (!checkCollision(kickRight)) {
        for (int i = 0; i < 4; i++) {
            point_1[i][0] = kickRight[i][0];
            point_1[i][1] = kickRight[i][1];
        }
        return;
    }
}

//---Left / Right Movement---//
void move(int& delta_x) {
    if (delta_x == 0 || isGameOver) return;

    int backup[4][2];
    for (int i = 0; i < 4; i++) {
        backup[i][0] = point_1[i][0];
        backup[i][1] = point_1[i][1];
    }

    // Disallow left/right movement for bomb piece
    if (isBomb) {
        delta_x = 0;
        return;
    }

    for (int i = 0; i < 4; i++) {
        point_1[i][0] += delta_x;
    }

    if (!anamoly()) {
        for (int i = 0; i < 4; i++) {
            point_1[i][0] = backup[i][0];
        }
    }

    delta_x = 0;
}
