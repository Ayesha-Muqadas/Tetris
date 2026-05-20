# 🎮 Retro-Pulse Tetris (C++ & SFML)

[![C++ Version](https://img.shields.io/badge/C%2B%2B-17-blue.svg?style=for-the-badge&logo=c%2B%2B)](https://en.cppreference.com/)
[![SFML Version](https://img.shields.io/badge/SFML-2.6-green.svg?style=for-the-badge&logo=sfml)](https://www.sfml-dev.org/)
[![Platform Support](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey.svg?style=for-the-badge)](https://github.com/)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg?style=for-the-badge)](LICENSE)

A polished, modern reimagining of the classic 1984 tile-matching puzzle game designed by Alexey Pajitnov. Built using **C++** and the **SFML (Simple and Fast Multimedia Library)**, **Retro-Pulse Tetris** elevates the traditional gameplay by incorporating high-fidelity visual elements, dynamic level structures, strategic items, and progressive difficulty systems.

---

## ✨ Key Features

*   🕹️ **Interactive State-Driven Menu System**: Beautiful, fully keyboard-driven layouts for the **Main Menu**, **Level Selection**, **Leaderboard**, **Help / Keys Panel**, and a semi-transparent **Pause Overlay** (`P` key) that dims active gameplay.
*   💣 **Golden Pulsing Bomb Drop**: A unique tactical mechanic that spawns a $1 \times 1$ pulsing bomb instead of a standard tetromino every 6th piece:
    *   **Color Match Blast**: Landing on a block of the *same* color triggers a global chain reaction, destroying all blocks of that color and awarding massive bonus points.
    *   **Proximity Blast**: Landing on a block of a *different* color triggers a local blast, destroying the hit block and up to 3 adjacent neighbors.
*   👻 **Shadow Drop Projection (Ghost Piece)**: A real-time, semi-transparent indicator outlining the exact landing location of the active piece. Supports instant locking via **Hard Drop** (Spacebar).
*   🔄 **Hold & Swap Chamber**: Press `C` during gameplay to hold the active tetromino (bombs excluded) and swap it with a queued piece.
*   ⏳ **Time-Based Bottom-Row Lockdown**: Every 5 minutes of play, the bottom-most active row of the matrix locks permanently, turning into non-interactive solid grey tiles. Gameplay height decreases, base falling speeds increase by $15\%$, and locked rows are automatically bypassed during line clears.
*   🏆 **Persistent Leaderboard**: Reads from and writes to `highscores.txt` automatically. If your score makes the top 10, the game prompts you for a name directly in-game using a custom text entry panel with a flashing cursor.
*   📊 **Glossmorphic HUD Sidebar**: Side panel displaying live stats (Score, Level, Lockdown Countdown, Countdown Progress Bar, Next piece queue, and Held piece).

---

## 🛠️ Controls

| Key | Action | Details |
| :---: | :--- | :--- |
| **`LEFT` Arrow** | **Move Left** | Shifts the piece one block to the left |
| **`RIGHT` Arrow** | **Move Right** | Shifts the piece one block to the right |
| **`UP` Arrow** | **Rotate** | Rotates the piece (incorporates automatic wall-kick adjustments) |
| **`DOWN` Arrow** | **Soft Drop** | Decreases delay to speed up falling |
| **`SPACEBAR`** | **Hard Drop** | Instantly drops and locks the piece at its shadow projection |
| **`C`** | **Hold / Swap** | Places active piece in hold chamber (usable once per turn) |
| **`P`** | **Pause / Resume** | Freezes active gameplay and brings up the Pause Menu overlay |
| **`BACKSPACE`** | **Go Back** | Navigates back in menus |

---

## 📐 Architecture & State Machine

The game is built upon a modular structure designed for optimal performance and compilation safety:

```mermaid
stateDiagram-v2
    [*] --> STATE_MAIN_MENU
    
    STATE_MAIN_MENU --> STATE_LEVEL_SELECT : [1] Start Game
    STATE_MAIN_MENU --> STATE_HIGH_SCORES : [2] High Scores
    STATE_MAIN_MENU --> STATE_HELP : [3] Help / Keys
    
    STATE_LEVEL_SELECT --> STATE_PLAYING : Select Level & Init
    STATE_PLAYING --> STATE_PAUSED : Press [P]
    STATE_PAUSED --> STATE_PLAYING : [5] Resume / Press [P]
    STATE_PAUSED --> STATE_MAIN_MENU : [4] Quit
    
    STATE_PLAYING --> STATE_NEW_HIGH_SCORE : Game Over (Qualified)
    STATE_PLAYING --> STATE_GAME_OVER : Game Over (Not Qualified)
    
    STATE_NEW_HIGH_SCORE --> STATE_MAIN_MENU : Save Score [Enter]
    STATE_GAME_OVER --> STATE_MAIN_MENU : Return [Enter/Space]
```

---

## 🚀 Setup & Build Instructions

### Prerequisites
Make sure you have **SFML (2.5+)** installed.
*   **Windows (MSYS2)**: `pacman -S mingw-w64-x86_64-sfml`
*   **Linux (Ubuntu/Debian)**: `sudo apt-get install libsfml-dev`

### 1. Building via CMake (Recommended / Cross-Platform)
This project is fully CMake-compliant, making it extremely easy to build on Windows, macOS, and Linux:

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### 2. Building via command line (GCC/MinGW)
If you have GCC/MinGW and SFML configured in your global path, run:

```bash
g++ main.cpp -lsfml-graphics -lsfml-window -lsfml-system -o tetris
./tetris
```

### 3. Setup in Dev-C++ or Code::Blocks
1.  Create a new **SFML Project** in your IDE.
2.  Add `main.cpp`, `functionality.h`, `utils.h`, and `pieces.h` to the project explorer.
3.  Go to Project Options -> **Linker** and add the following flags:
    `-lsfml-graphics`, `-lsfml-window`, `-lsfml-system`
4.  Ensure that the `img` asset directory is located in the working directory of your executable.
5.  Click **Compile & Run (F11)**.

### 4. Setup in Visual Studio with NuGet
1.  Open `i221153_project-F.sln` in Visual Studio.
2.  Right-click the project `i221153_project-F` and choose **Manage NuGet Packages...**.
3.  Search for `sfml` and install the native SFML package.
4.  Restore packages, then build the project.
5.  Run the executable from the generated output folder.

> If the `sfml` package does not appear, install SFML manually from https://www.sfml-dev.org/ and configure the include/lib paths in Visual Studio.

---

## 📁 Repository Structure

```
├── img/
│   ├── background.png        # Gameplay background texture
│   ├── frame.png             # Game board bounding frame
│   ├── tiles.png             # Block and bomb texture sprites
│   └── Raleway-Black.ttf     # Dynamic HUD typography font
├── main.cpp                  # Entry point & Game Loop State Machine
├── functionality.h           # Core physics, scoring, rotations & bomb logic
├── utils.h                   # Global coordinates, grid variables, and collisions
├── pieces.h                  # Standard Tetrimino matrix shapes definitions
├── highscores.txt            # Persistent local leaderboard storage
├── CMakeLists.txt            # Cross-platform CMake Build Configuration
└── README.md                 # Detailed repository guide
```

---

## 📜 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
