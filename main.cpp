#include <iostream>
#include <SFML/Graphics.hpp>
#include <time.h>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <cstring>
#include <cmath>

#include "utils.h"
#include "pieces.h"
#include "functionality.h"

using namespace sf;

//---Global Definitions and Enums---//
enum GameState {
    STATE_MAIN_MENU,
    STATE_LEVEL_SELECT,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_HIGH_SCORES,
    STATE_HELP,
    STATE_GAME_OVER,
    STATE_NEW_HIGH_SCORE
};

GameState gameState = STATE_MAIN_MENU;
GameState previousState = STATE_MAIN_MENU; // to return from Help/HighScores to Pause or Main Menu

float baseDelay = 0.3f;
std::string inputName = "";

//---High Score Struct & Helpers---//
struct HighScoreEntry {
    char name[32];
    int score;
};

std::vector<HighScoreEntry> loadHighScores() {
    std::vector<HighScoreEntry> scores;
    std::ifstream infile("highscores.txt");
    if (infile.is_open()) {
        std::string name;
        int val;
        while (infile >> name >> val) {
            HighScoreEntry entry;
            strncpy(entry.name, name.c_str(), sizeof(entry.name) - 1);
            entry.name[sizeof(entry.name) - 1] = '\0';
            entry.score = val;
            scores.push_back(entry);
        }
        infile.close();
    }

    // Default scoreboard if file empty or missing
    while (scores.size() < 10) {
        HighScoreEntry defaultEntry;
        sprintf(defaultEntry.name, "Player%d", (int)scores.size() + 1);
        defaultEntry.score = (10 - (int)scores.size()) * 50;
        scores.push_back(defaultEntry);
    }

    // Sort descending
    std::sort(scores.begin(), scores.end(), [](const HighScoreEntry& a, const HighScoreEntry& b) {
        return a.score > b.score;
    });

    if (scores.size() > 10) {
        scores.resize(10);
    }

    return scores;
}

void saveHighScores(const std::vector<HighScoreEntry>& scores) {
    std::ofstream outfile("highscores.txt");
    if (outfile.is_open()) {
        for (const auto& entry : scores) {
            outfile << entry.name << " " << entry.score << "\n";
        }
        outfile.close();
    }
}

bool qualifiesForHighScore(int sc, const std::vector<HighScoreEntry>& scores) {
    if (scores.size() < 10) return true;
    return sc > scores.back().score;
}

//---Text Drawing Helper---//
void drawText(RenderWindow& window, Font& font, const std::string& str, int size, Color color, float x, float y, bool bold = true) {
    Text text;
    text.setFont(font);
    text.setString(str);
    text.setCharacterSize(size);
    text.setFillColor(color);
    if (bold) {
        text.setStyle(Text::Bold);
    }
    text.setPosition(x, y);
    window.draw(text);
}

//---Hard Drop Feature---//
void hardDrop() {
    if (isGameOver) return;
    int shadowCoords[4][2];
    getShadow(shadowCoords);

    // Apply shadow positions to point_1
    for (int i = 0; i < 4; i++) {
        point_1[i][0] = shadowCoords[i][0];
        point_1[i][1] = shadowCoords[i][1];
    }

    if (isBomb) {
        int bombCol = point_1[0][0];
        int bombRow = point_1[0][1];

        int targetRow = bombRow + 1;
        if (targetRow < M && gameGrid[targetRow][bombCol] != 0) {
            triggerBombBlast(targetRow, bombCol);
        } else if (bombRow < M && gameGrid[bombRow][bombCol] != 0) {
            triggerBombBlast(bombRow, bombCol);
        }
        isBomb = false;
        spawnPiece();
    } else {
        bool placedSuccessfully = true;
        for (int i = 0; i < 4; i++) {
            int r = point_1[i][1];
            int c = point_1[i][0];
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

    check_lines();
}

int main() {
    srand(time(0));
    RenderWindow window(VideoMode(400, 500), title);

    Texture obj1, obj2, obj3;
    obj1.loadFromFile("img/tiles.png");
    obj2.loadFromFile("img/background.png");
    obj3.loadFromFile("img/frame.png");
    Sprite sprite(obj1), background(obj2), frame(obj3);

    int delta_x = 0;
    float timer = 0, delay = 0.3;
    bool rotate = 0;
    Clock clock;

    Font font;
    // Load font from relative path (Windows compatible)
    if (!font.loadFromFile("img/Raleway-Black.ttf")) {
        std::cerr << "Error loading Raleway-Black.ttf from img/" << std::endl;
    }

    float difficultyTimer = 0.0f;
    Clock cursorClock;

    while (window.isOpen()) {
        float time = clock.getElapsedTime().asSeconds();
        clock.restart();

        if (gameState == STATE_PLAYING) {
            timer += time;
            gameplayTimer += time;
            difficultyTimer += time;

            // Locked row timer: locks bottom row every 5 minutes (300 seconds)
            if (difficultyTimer >= 300.0f) {
                difficultyTimer = 0.0f;
                int bottomActive = M - 1;
                while (bottomActive >= 0 && rowLocked[bottomActive]) {
                    bottomActive--;
                }

                if (bottomActive >= 0) {
                    rowLocked[bottomActive] = true;
                    for (int j = 0; j < N; j++) {
                        gameGrid[bottomActive][j] = 8; // Color index 8 for locked grey rows
                    }
                    if (!anamoly()) {
                        isGameOver = true;
                    }
                }
                // Increase speed difficulty (decrease delay by 15%)
                baseDelay *= 0.85f;
            }

            if (isGameOver) {
                auto highScores = loadHighScores();
                if (qualifiesForHighScore(score, highScores)) {
                    inputName = "";
                    gameState = STATE_NEW_HIGH_SCORE;
                } else {
                    gameState = STATE_GAME_OVER;
                }
            }
        }

        //---Event Listening Part---//
        Event e;
        while (window.pollEvent(e)) {
            if (e.type == Event::Closed)
                window.close();

            if (e.type == Event::KeyPressed) {
                if (gameState == STATE_MAIN_MENU) {
                    if (e.key.code == Keyboard::Num1) {
                        gameState = STATE_LEVEL_SELECT;
                    } else if (e.key.code == Keyboard::Num2) {
                        previousState = STATE_MAIN_MENU;
                        gameState = STATE_HIGH_SCORES;
                    } else if (e.key.code == Keyboard::Num3) {
                        previousState = STATE_MAIN_MENU;
                        gameState = STATE_HELP;
                    } else if (e.key.code == Keyboard::Num4) {
                        window.close();
                    }
                }
                else if (gameState == STATE_LEVEL_SELECT) {
                    if (e.key.code == Keyboard::Num1) {
                        currentLevel = 1;
                        baseDelay = 0.6f;
                        initGame();
                        difficultyTimer = 0.0f;
                        gameState = STATE_PLAYING;
                    } else if (e.key.code == Keyboard::Num2) {
                        currentLevel = 2;
                        baseDelay = 0.3f;
                        initGame();
                        difficultyTimer = 0.0f;
                        gameState = STATE_PLAYING;
                    } else if (e.key.code == Keyboard::BackSpace || e.key.code == Keyboard::Escape) {
                        gameState = STATE_MAIN_MENU;
                    }
                }
                else if (gameState == STATE_HIGH_SCORES) {
                    if (e.key.code == Keyboard::BackSpace || e.key.code == Keyboard::Escape) {
                        gameState = previousState;
                    }
                }
                else if (gameState == STATE_HELP) {
                    if (e.key.code == Keyboard::BackSpace || e.key.code == Keyboard::Escape) {
                        gameState = previousState;
                    }
                }
                else if (gameState == STATE_PLAYING) {
                    if (e.key.code == Keyboard::Up) {
                        rotate = true;
                    } else if (e.key.code == Keyboard::Left) {
                        delta_x = -1;
                    } else if (e.key.code == Keyboard::Right) {
                        delta_x = 1;
                    } else if (e.key.code == Keyboard::C) {
                        holdPiece();
                    } else if (e.key.code == Keyboard::Space) {
                        hardDrop();
                    } else if (e.key.code == Keyboard::P) {
                        gameState = STATE_PAUSED;
                    }
                }
                else if (gameState == STATE_PAUSED) {
                    if (e.key.code == Keyboard::Num1) {
                        initGame();
                        difficultyTimer = 0.0f;
                        gameState = STATE_PLAYING;
                    } else if (e.key.code == Keyboard::Num2) {
                        previousState = STATE_PAUSED;
                        gameState = STATE_HIGH_SCORES;
                    } else if (e.key.code == Keyboard::Num3) {
                        previousState = STATE_PAUSED;
                        gameState = STATE_HELP;
                    } else if (e.key.code == Keyboard::Num4) {
                        gameState = STATE_MAIN_MENU;
                    } else if (e.key.code == Keyboard::Num5 || e.key.code == Keyboard::P) {
                        gameState = STATE_PLAYING;
                    }
                }
                else if (gameState == STATE_GAME_OVER) {
                    if (e.key.code == Keyboard::Enter || e.key.code == Keyboard::Space) {
                        gameState = STATE_MAIN_MENU;
                    }
                }
            }

            // Name entering for high score
            if (gameState == STATE_NEW_HIGH_SCORE && e.type == Event::TextEntered) {
                if (e.text.unicode == 8) { // Backspace
                    if (!inputName.empty()) {
                        inputName.pop_back();
                    }
                } else if (e.text.unicode == 13) { // Enter
                    if (!inputName.empty()) {
                        HighScoreEntry entry;
                        strncpy(entry.name, inputName.c_str(), sizeof(entry.name) - 1);
                        entry.name[sizeof(entry.name) - 1] = '\0';
                        entry.score = score;

                        auto highScores = loadHighScores();
                        highScores.push_back(entry);

                        std::sort(highScores.begin(), highScores.end(), [](const HighScoreEntry& a, const HighScoreEntry& b) {
                            return a.score > b.score;
                        });

                        if (highScores.size() > 10) {
                            highScores.resize(10);
                        }

                        saveHighScores(highScores);
                        inputName.clear();
                        gameState = STATE_MAIN_MENU;
                    }
                } else if (e.text.unicode >= 32 && e.text.unicode < 127 && inputName.size() < 10) {
                    // Capping at 10 chars, ignore spaces
                    if (e.text.unicode != ' ') {
                        inputName += static_cast<char>(e.text.unicode);
                    }
                }
            }
        }

        // Soft drop
        delay = baseDelay;
        if (gameState == STATE_PLAYING && Keyboard::isKeyPressed(Keyboard::Down)) {
            delay = 0.05f;
        }

        //--- Game Loop Calls ---//
        if (gameState == STATE_PLAYING) {
            fallingPiece(timer, delay);
            move(delta_x);
            rot__(rotate);
            check_lines();
            rotate = false;
        }

        window.clear(Color::Black);

        //--- Draw Scene based on Game State ---//
        if (gameState == STATE_MAIN_MENU) {
            window.draw(background);
            RectangleShape overlay(Vector2f(400, 500));
            overlay.setFillColor(Color(10, 10, 20, 230));
            window.draw(overlay);

            drawText(window, font, "TETRIS", 48, Color(255, 215, 0), 100, 60);
            drawText(window, font, "RETRO-PULSE", 18, Color(0, 210, 255), 130, 120);

            drawText(window, font, "[1] START NEW GAME", 16, Color::White, 80, 220);
            drawText(window, font, "[2] HIGH SCORES", 16, Color::White, 80, 260);
            drawText(window, font, "[3] HELP / KEYS", 16, Color::White, 80, 300);
            drawText(window, font, "[4] EXIT GAME", 16, Color::White, 80, 340);

            drawText(window, font, "Use number keys to select", 12, Color(120, 120, 130), 115, 430, false);
        }
        else if (gameState == STATE_LEVEL_SELECT) {
            window.draw(background);
            RectangleShape overlay(Vector2f(400, 500));
            overlay.setFillColor(Color(10, 10, 20, 230));
            window.draw(overlay);

            drawText(window, font, "SELECT LEVEL", 26, Color(0, 210, 255), 100, 80);

            drawText(window, font, "[1] BEGINNER", 18, Color(255, 215, 0), 70, 190);
            drawText(window, font, "4 shapes - Relaxed Pace", 13, Color(170, 170, 180), 70, 215, false);

            drawText(window, font, "[2] ADVANCED", 18, Color(255, 215, 0), 70, 270);
            drawText(window, font, "7 shapes - Rapid Pace", 13, Color(170, 170, 180), 70, 295, false);

            drawText(window, font, "Press [Backspace] to go back", 12, Color(120, 120, 130), 110, 420, false);
        }
        else if (gameState == STATE_HIGH_SCORES) {
            window.draw(background);
            RectangleShape overlay(Vector2f(400, 500));
            overlay.setFillColor(Color(10, 10, 20, 230));
            window.draw(overlay);

            drawText(window, font, "HIGH SCORES", 28, Color(255, 215, 0), 100, 35);
            drawText(window, font, "RANK    NAME         SCORE", 12, Color(0, 210, 255), 65, 95);

            auto hs = loadHighScores();
            for (size_t i = 0; i < hs.size(); i++) {
                Color rankColor = Color::White;
                if (i == 0) rankColor = Color(255, 215, 0); // Gold
                else if (i == 1) rankColor = Color(200, 200, 200); // Silver
                else if (i == 2) rankColor = Color(205, 127, 50); // Bronze

                std::string rankStr = std::to_string(i + 1) + ".";
                if (i + 1 < 10) rankStr = " " + rankStr;

                std::string nameStr = hs[i].name;
                while (nameStr.length() < 12) nameStr += " ";

                std::string scoreStr = std::to_string(hs[i].score);

                drawText(window, font, rankStr + "    " + nameStr + "   " + scoreStr, 13, rankColor, 65, 125 + i * 26, false);
            }

            drawText(window, font, "Press [Backspace] to return", 12, Color(120, 120, 130), 110, 440, false);
        }
        else if (gameState == STATE_HELP) {
            window.draw(background);
            RectangleShape overlay(Vector2f(400, 500));
            overlay.setFillColor(Color(10, 10, 20, 230));
            window.draw(overlay);

            drawText(window, font, "HOW TO PLAY", 24, Color(255, 215, 0), 120, 30);

            drawText(window, font, "CONTROLS:", 14, Color(0, 210, 255), 40, 80);
            drawText(window, font, "UP Arrow     - Rotate Piece\nLEFT/RIGHT   - Move Piece\nDOWN Arrow   - Soft Drop\nSPACEBAR     - Hard Drop (Instant)\nC Key        - Hold / Swap Piece\nP Key        - Pause / Resume", 12, Color::White, 40, 105, false);

            drawText(window, font, "RULES & FEATURES:", 14, Color(0, 210, 255), 40, 230);
            drawText(window, font, "- Bomb (pulsing gold) falls every 6 pieces.\n- Match color: wipes out ALL blocks of that color.\n- No match: wipes out hit block + 3 neighbors.\n- Lockdown: every 5 minutes, bottom-most row\n  locks permanently into grey blocks!\n- Levels: Beginner has 4 shapes; Advanced has 7.", 11, Color::White, 40, 255, false);

            drawText(window, font, "Press [Backspace] to return", 12, Color(120, 120, 130), 110, 440, false);
        }
        else if (gameState == STATE_PLAYING || gameState == STATE_PAUSED) {
            // Gameplay Scene Drawing
            window.draw(background);

            // 1. Draw static grid blocks (including locked rows)
            for (int i = 0; i < M; i++) {
                for (int j = 0; j < N; j++) {
                    if (gameGrid[i][j] == 0)
                        continue;

                    if (gameGrid[i][j] == 8) {
                        // Render locked row grey blocks
                        sprite.setTextureRect(IntRect(1 * 18, 0, 18, 18));
                        sprite.setColor(Color(90, 90, 95, 255));
                    } else {
                        sprite.setTextureRect(IntRect(gameGrid[i][j] * 18, 0, 18, 18));
                        sprite.setColor(Color::White);
                    }
                    sprite.setPosition(j * 18, i * 18);
                    sprite.move(28, 31);
                    window.draw(sprite);
                }
            }

            // 2. Draw Shadow Piece (if not a bomb)
            if (!isBomb && !isGameOver) {
                int shadow[4][2];
                getShadow(shadow);
                for (int i = 0; i < 4; i++) {
                    sprite.setTextureRect(IntRect(colorNum * 18, 0, 18, 18));
                    sprite.setPosition(shadow[i][0] * 18, shadow[i][1] * 18);
                    sprite.move(28, 31);
                    // Draw semi-transparent
                    sprite.setColor(Color(255, 255, 255, 75));
                    window.draw(sprite);
                }
                sprite.setColor(Color::White);
            }

            // 3. Draw active falling piece (or bomb)
            for (int i = 0; i < 4; i++) {
                if (isBomb) {
                    // Gold pulsing block animation
                    static float pulseTime = 0.0f;
                    pulseTime += 0.01f;
                    int alpha = 175 + 80 * sin(pulseTime * 5.0f);
                    sprite.setTextureRect(IntRect(colorNum * 18, 0, 18, 18));
                    sprite.setColor(Color(255, 215, 0, alpha)); // Golden Pulsing Bomb
                } else {
                    sprite.setTextureRect(IntRect(colorNum * 18, 0, 18, 18));
                    sprite.setColor(Color::White);
                }
                sprite.setPosition(point_1[i][0] * 18, point_1[i][1] * 18);
                sprite.move(28, 31);
                window.draw(sprite);
            }
            sprite.setColor(Color::White);

            // 4. Draw Right Sidebar Glass Panel
            RectangleShape sidePanel(Vector2f(144, 360));
            sidePanel.setPosition(228, 31);
            sidePanel.setFillColor(Color(12, 12, 22, 210));
            sidePanel.setOutlineThickness(1.5f);
            sidePanel.setOutlineColor(Color(0, 191, 255, 120));
            window.draw(sidePanel);

            // Sidebar stats
            drawText(window, font, "SCORE", 10, Color(0, 210, 255), 238, 45);
            drawText(window, font, std::to_string(score), 18, Color::White, 238, 60);

            drawText(window, font, "LEVEL", 10, Color(0, 210, 255), 238, 92);
            drawText(window, font, (currentLevel == 1 ? "Beginner" : "Advanced"), 12, Color(255, 215, 0), 238, 107);

            // Next Piece Box
            drawText(window, font, "NEXT", 10, Color(0, 210, 255), 238, 137);
            RectangleShape nextBox(Vector2f(50, 45));
            nextBox.setPosition(238, 155);
            nextBox.setFillColor(Color(5, 5, 10, 180));
            nextBox.setOutlineThickness(1.0f);
            nextBox.setOutlineColor(Color(80, 80, 90));
            window.draw(nextBox);

            if (!isBomb && nextPieceType >= 0 && nextPieceType < 7) {
                // Draw next piece preview
                for (int i = 0; i < 4; i++) {
                    sprite.setTextureRect(IntRect(nextColorNum * 18, 0, 18, 18));
                    sprite.setColor(Color::White);
                    // Center and scale a bit inside box
                    float px = 241 + (BLOCKS[nextPieceType][i] % 2) * 15;
                    float py = 160 + (BLOCKS[nextPieceType][i] / 2) * 15;
                    sprite.setPosition(px, py);
                    sprite.setScale(0.8f, 0.8f);
                    window.draw(sprite);
                }
                sprite.setScale(1.0f, 1.0f); // Reset scale
            }

            // Held Piece Box
            drawText(window, font, "HOLD", 10, Color(0, 210, 255), 238, 217);
            RectangleShape holdBox(Vector2f(50, 45));
            holdBox.setPosition(238, 235);
            holdBox.setFillColor(Color(5, 5, 10, 180));
            holdBox.setOutlineThickness(1.0f);
            holdBox.setOutlineColor(Color(80, 80, 90));
            window.draw(holdBox);

            if (heldPieceType != -1) {
                for (int i = 0; i < 4; i++) {
                    sprite.setTextureRect(IntRect(heldColorNum * 18, 0, 18, 18));
                    sprite.setColor(Color::White);
                    float px = 241 + (BLOCKS[heldPieceType][i] % 2) * 15;
                    float py = 240 + (BLOCKS[heldPieceType][i] / 2) * 15;
                    sprite.setPosition(px, py);
                    sprite.setScale(0.8f, 0.8f);
                    window.draw(sprite);
                }
                sprite.setScale(1.0f, 1.0f);
            }

            // Lock Countdown Timer
            drawText(window, font, "LOCK IN", 10, Color(0, 210, 255), 238, 297);
            float timeLeft = 300.0f - difficultyTimer;
            if (timeLeft < 0.0f) timeLeft = 0.0f;
            int mins = (int)timeLeft / 60;
            int secs = (int)timeLeft % 60;
            std::string timeStr = std::to_string(mins) + ":" + (secs < 10 ? "0" : "") + std::to_string(secs);
            drawText(window, font, timeStr, 14, Color::White, 238, 312);

            // Timer Progress Bar
            RectangleShape timeBarBg(Vector2f(120, 5));
            timeBarBg.setPosition(240, 335);
            timeBarBg.setFillColor(Color(50, 50, 60));
            window.draw(timeBarBg);

            float fillPercent = timeLeft / 300.0f;
            RectangleShape timeBarFill(Vector2f(120.0f * fillPercent, 5));
            timeBarFill.setPosition(240, 335);
            timeBarFill.setFillColor(timeLeft < 15.0f ? Color(255, 50, 50) : Color(0, 220, 255));
            window.draw(timeBarFill);

            // 5. Draw playing field board frame
            window.draw(frame);

            // 6. Draw Pause Screen Overlay
            if (gameState == STATE_PAUSED) {
                RectangleShape pauseOverlay(Vector2f(400, 500));
                pauseOverlay.setFillColor(Color(10, 10, 20, 210));
                window.draw(pauseOverlay);

                RectangleShape pauseBox(Vector2f(260, 250));
                pauseBox.setPosition(70, 120);
                pauseBox.setFillColor(Color(15, 15, 30, 240));
                pauseBox.setOutlineThickness(2.0f);
                pauseBox.setOutlineColor(Color(0, 191, 255, 150));
                window.draw(pauseBox);

                drawText(window, font, "GAME PAUSED", 20, Color(255, 215, 0), 125, 140);
                drawText(window, font, "[1] RESTART GAME", 13, Color::White, 95, 190);
                drawText(window, font, "[2] VIEW HIGH SCORES", 13, Color::White, 95, 220);
                drawText(window, font, "[3] VIEW CONTROLS / HELP", 13, Color::White, 95, 250);
                drawText(window, font, "[4] EXIT TO MAIN MENU", 13, Color::White, 95, 280);
                drawText(window, font, "[5] CONTINUE GAME", 13, Color(0, 210, 255), 95, 310);
            }
        }
        else if (gameState == STATE_GAME_OVER) {
            window.draw(background);
            RectangleShape overlay(Vector2f(400, 500));
            overlay.setFillColor(Color(20, 10, 10, 235));
            window.draw(overlay);

            drawText(window, font, "GAME OVER", 36, Color(255, 50, 50), 90, 130);

            drawText(window, font, "FINAL SCORE: " + std::to_string(score), 18, Color::White, 100, 210);
            drawText(window, font, "LINES CLEARED: " + std::to_string(linesCleared), 14, Color(170, 170, 180), 120, 250, false);

            drawText(window, font, "Press [Enter] to return to Menu", 13, Color(0, 210, 255), 90, 360, false);
        }
        else if (gameState == STATE_NEW_HIGH_SCORE) {
            window.draw(background);
            RectangleShape overlay(Vector2f(400, 500));
            overlay.setFillColor(Color(10, 20, 15, 235));
            window.draw(overlay);

            drawText(window, font, "NEW HIGH SCORE!", 26, Color(255, 215, 0), 80, 80);
            drawText(window, font, "YOUR SCORE: " + std::to_string(score), 18, Color(0, 210, 255), 115, 140);

            drawText(window, font, "ENTER NAME:", 14, Color::White, 140, 210);

            // Typing Box Panel
            RectangleShape inputBox(Vector2f(220, 40));
            inputBox.setPosition(90, 240);
            inputBox.setFillColor(Color(25, 25, 35));
            inputBox.setOutlineThickness(1.5f);
            inputBox.setOutlineColor(Color(0, 191, 255, 180));
            window.draw(inputBox);

            // Pulsing cursor
            bool showCursor = (cursorClock.getElapsedTime().asMilliseconds() % 1000) < 500;
            std::string cursorStr = showCursor ? "_" : "";
            drawText(window, font, inputName + cursorStr, 18, Color::White, 105, 246, false);

            drawText(window, font, "Press [Enter] to save", 12, Color(120, 120, 130), 130, 310, false);
        }

        window.display();
    }

    return 0;
}
