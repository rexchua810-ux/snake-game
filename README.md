<p align="center">
  <img src="docs/neonsnaketitle.png" alt="Neon Snake cover" width="360">
</p>

<p align="center">
  A cyberpunk Snake game written in C with Raylib.<br>
  Metal floors, neon lights, three boosters, golden apples, two game modes and music made entirely in code.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/language-C-00599C?logo=c&logoColor=white" alt="C">
  <img src="https://img.shields.io/badge/Raylib-6.2-ff2dc8" alt="Raylib 6.2">
  <img src="https://img.shields.io/badge/build-make-aa50ff" alt="make">
  <img src="https://img.shields.io/badge/macOS-Apple%20Silicon-333333?logo=apple&logoColor=white" alt="macOS">
  <img src="https://img.shields.io/badge/itch.io-HTML5-fa5c5c?logo=itchdotio&logoColor=white" alt="itch.io">
  <img src="https://img.shields.io/badge/team-solo-00f0ff" alt="Solo">
</p>

## Table of Contents

| | | |
| --- | --- | --- |
| [Team](#1-team) | [Links](#2-links) | [About the Game](#3-about-the-game) |
| [How to Build and Run](#4-how-to-build-and-run) | [Controls](#5-controls) | [Features](#6-features) |
| [Tools and Libraries Used](#7-tools-and-libraries-used) | [Use of Generative AI](#8-use-of-generative-ai--required) | [Notes](#9-notes-code-structure-diagrams-and-settings) |

---

## 1) Team

| Student ID | Contribution (parts worked on) |
| --- | --- |
| F74155318 | Whole project (solo): map system, booster system, Advanced Part (start menu, game modes, levels, golden apple, lives and countdown, best scores, effects, sound and music, pixel-art graphics),README, itch.io upload, video edit|

## 2) Links

| | |
| --- | --- |
| 🎮 **Playable game (itch.io, HTML5)** | `ITCH_IO_LINK` |
| 🎬 **Code walkthrough video** | `WALKTHROUGH_VIDEO_LINK` |
| ⏱️ **1-minute gameplay showcase video** | `SHOWCASE_VIDEO_LINK` |

## 3) About the Game

Neon Snake is the classic Snake game set on a glowing metal floor in a cyberpunk world. You guide an armored snake around the map, eat apples to grow, and avoid the walls, the obstacles and your own body.

| Item | Effect |
| --- | --- |
| 🍎 **Apple** | +1 point, the snake grows by one segment |
| 🌟 **Golden apple** | +3 points, the snake grows. Disappears after 6 seconds. |
| ⚡ **Booster** | A random effect: Speed Booster, Size Reducer or Extra Life |
| 🧱 **Obstacle** | Costs a life (except during the 2-second shield after a respawn) |

- **Every 5 apples** the level goes up: the snake gets faster and another obstacle appears.
- **Classic mode:** reach 20 points to win. **Endless mode:** no win score, play for a new best score.

Particle bursts, screen shake, a scrolling starry background and different chiptune music for every screen (all generated in code) make every move feel alive.

**Screenshots**

| Gameplay | Pause | Game Over |
| :---: | :---: | :---: |
| <img src="docs/gameplay.png" width="250"> | <img src="docs/gamepause.png" width="250"> | <img src="docs/gameover.png" width="250"> |

## 4) How to Build and Run

| | |
| --- | --- |
| **Language** | C |
| **Compiler / tools** | clang, make, [Raylib](https://www.raylib.com/) (graphics, input, audio) |
| **Platform tested on** | macOS (Apple Silicon) |

**1. Install Raylib** (macOS, with Homebrew)

```bash
brew install raylib pkg-config
```

**2. Get the code and build**

```bash
git clone https://github.com/rexchua810-ux/snake-game.git
cd snake-game
make          # build (only recompiles changed files)
```

**3. Run**

```bash
./snake       # or: make run (build and run in one step)
```

> [!NOTE]
> Start the game from the project folder: it loads the images and the font from `assets/`
> and saves `highscore.txt` in the current folder. `make clean` deletes the compiled files.

## 5) Controls

**Start menu**

| Key | Action |
| --- | --- |
| `↑` `↓` | Choose Width, Height or Mode |
| `←` `→`, `0`-`9`, `Backspace` | Change the selected value |
| `Enter` | Start the game |

**In game**

| Key | Action |
| --- | --- |
| `W` `A` `S` `D` | Move up / left / down / right |
| `P` | Pause / resume (while paused: `R` restart, `M` menu) |
| `N` | Music on / off (works on every screen) |

**After winning or losing**

| Key | Action |
| --- | --- |
| `R` | Restart with the same map size and mode |
| `M` | Back to the start menu |
| `Q` | Quit the program |

## 6) Features

### Basic Part

| Requirement | How it is done |
| --- | --- |
| **Map size input** | On the start menu the player enters the width and height (5 to 30 each, can be different; default 15 x 12). |
| **Map with `malloc`** | The map is a 2D `int` array: one array of row pointers plus one array per row, freed with `free` when the round ends or the player returns to the menu. |
| **Random items** | Food, obstacles and boosters are placed on random empty cells with `rand()`. |
| **Movement and growth** | W/A/S/D controls the snake, and it grows by one segment for every apple. |
| **Lose** | Hitting a wall or its own body loses a life; with no lives left the game is over. |
| **Win** | In Classic mode, reach **20 points**. |
| **Restart / quit** | The end screen asks the player to restart (R), go back to the menu (M) or quit (Q). |
| **Functions** | `main` only initializes, runs the game loop and cleans up. The work is split into short functions in separate files (see *Code structure*). |
| **Pointers, no globals** | All game state lives in one `Game` struct that is passed to every function by pointer (`Game *g`). There are no global variables. |

**Booster system:** a booster item is always on the map. When the snake eats it, `rand() % 3` picks one of three boosters, and its name is shown on screen:

| Booster | Effect |
| --- | --- |
| ⚡ **Speed Booster** | The snake moves 1.5 times faster for 3 seconds (yellow body and a timer bar in the top bar). |
| ✂️ **Size Reducer** | Removes 3 segments (the snake is never shorter than 3). |
| ❤️ **Extra Life** | +1 life (a new heart pops in the top bar). After a crash the snake respawns at the start instead of ending the game. |

### Advanced Part

**Gameplay**

- **Two game modes:** *Classic* (reach 20 points to win) and *Endless* (no win score, beat your best score).
- **Level system:** every 5 apples the level goes up. The snake gets a little faster (up to a speed limit) and one more obstacle appears.
- **Golden apple:** after eating an apple there is a 1 in 4 chance a golden apple appears. It is worth 3 points, glows, shows a ring timer and disappears after 6 seconds.
- **Fair obstacles:** never on the edge cells, never touching another obstacle (not even diagonally), never on the start row and never within 4 cells of the snake's head.
- **Lives, respawn and countdown:** a 3-2-1 countdown (with beeps) at the start and after losing a life. After a respawn the snake is invincible against obstacles for 2 seconds.
- **Best scores saved to a file:** the best score of each mode is saved in `highscore.txt` (`fopen`, `fprintf`, `fscanf`). The top bar shows it, with a "NEW!" mark when you beat it.

**Screens**

- **Start menu with in-window input:** map size and mode are entered inside the game window (needed for the HTML5 version, which has no terminal).
- **Pause screen:** a panel with Resume / Restart / Menu.
- **Animated end screen:** "YOU WIN" or "GAME OVER" grows in, then the score, best score, length, apples, golden apples and level count up one by one. "NEW BEST!" for a new record, and fireworks when you win.

**Graphics and sound**

- **Pixel-art sprites:** snake head, body, corner and tail, apple, booster and obstacle. Body pieces rotate automatically to form lines and corners, and the head and tail slide smoothly between cells.
- **Drawn in code:** a metal floor with rivets, a pulsing neon energy grid, blinking warning lights on obstacles, and a scrolling grid with twinkling stars as the background.
- **Effects:** particle bursts and floating "+1" / "+3" text when eating, screen shake and a red flash on game over (stored in fixed-size arrays inside the `Game` struct).
- **Sound and music made in code:** every sound effect and four music tracks (menu, game, win, game over) are built from square and triangle waves sample by sample and loaded with `LoadSoundFromWave`. The track changes with the screen. No audio files are needed.
- **Pixel font:** all text uses the VT323 font (`LoadFontEx`), with Raylib's default font as a fallback.
- **Resizable window:** the game is drawn on a fixed 600 x 660 canvas (`RenderTexture2D`) and scaled to fit any window size without stretching.

## 7) Tools and Libraries Used

- **[Raylib](https://www.raylib.com/)** by Ramon Santamaria and contributors: window, graphics, keyboard input and audio
- **C standard library:** `malloc` / `free`, `rand` / `srand`, `fopen` / `fscanf` / `fprintf`, `snprintf`, math functions
- **make:** build system (`Makefile`)
- **Git / GitHub:** version control
- **VT323 font** by Peter Hull: [Google Fonts](https://fonts.google.com/specimen/VT323), SIL Open Font License 1.1 (see `assets/OFL.txt`)
- **Google Gemini:** generated the pixel-art sprites and the start-menu cover image
- **Claude (Anthropic) and Claude Code:** AI assistance with code, see below

## 8) Use of Generative AI  (required)

- **Code:** I used Claude (claude.ai) and the Claude Code extension in VS Code as a tutor and coding assistant. They helped plan the game architecture, wrote and explained code step by step (map, snake movement, boosters, levels, game modes, best scores, effects, sound synthesis and drawing), helped split `main.c` into modules and reorganize the code into smaller functions, and translated the code comments into English. Claude also wrote automated tests that played the game with simulated W/A/S/D key presses to look for bugs. Some commits were made directly by Claude Code, and others list Claude as co-author; the commit history shows this. Every source file starts with a short comment that points to this section.
- **Graphics:** The pixel-art sprites and the start-menu cover were generated with Google Gemini. Scripts written with AI help removed their backgrounds and resized them to the tile size.
- **How I checked the output:** I built and played the game after every step, tested each feature (eating, crashing, every booster, golden apple, levels, both modes, countdown, pause, best scores, restart and menu), committed each feature separately, and read through the code so that I can explain every part in the walkthrough video.

## 9) Notes

### Code structure

```
snake-game/
├── main.c       program entry: initialize → game loop → clean up
├── game.h       constants, colors, structs, shared functions
├── map.c        the map (malloc) and placing items fairly with rand()
├── game.c       game rules: steps, crashes, eating, boosters, lives, levels, best scores
├── input.c      keyboard input for the start menu and the snake
├── assets.c     sound and music generated in code, loading images and the font
├── draw.c       all drawing: background, map, snake, top bar, menu, pause and end screens
├── effects.c    particles, floating text, screen shake, flash, music switching
├── Makefile
└── assets/
    ├── head.png, body.png, corner.png, tail.png   snake sprites
    ├── apple.png, booster.png, obstacle.png       item sprites
    ├── cover.png                                  start menu cover
    ├── VT323-Regular.ttf                          pixel font
    └── OFL.txt                                    font license
```

### How the files work together

```mermaid
flowchart LR
    main["main.c<br>game loop"] --> game["game.c<br>rules"]
    main --> draw["draw.c<br>drawing"]
    main --> assets["assets.c<br>sounds, images, font"]
    game --> map["map.c<br>map and items"]
    game --> input["input.c<br>keyboard"]
    game --> effects["effects.c<br>effects and music"]
    draw --> map
```

Every file includes `game.h`, and every function receives the same `Game *g`, so no global variables are needed.

### Game screens

```mermaid
stateDiagram-v2
    [*] --> MENU
    MENU --> PLAYING: Enter
    PLAYING --> PLAYING: crash with lives left (respawn and countdown)
    PLAYING --> WIN: reach 20 points (Classic)
    PLAYING --> LOSE: crash with no lives left
    PLAYING --> MENU: P, then M
    WIN --> PLAYING: R
    LOSE --> PLAYING: R
    WIN --> MENU: M
    LOSE --> MENU: M
    WIN --> [*]: Q
    LOSE --> [*]: Q
```

### One step of the snake (`stepGame` in `game.c`)

```mermaid
flowchart TD
    A["timer reaches the move time"] --> B["takeQueuedDirection<br>use the next queued W/A/S/D key"]
    B --> C{"nextHeadPosition<br>still inside the map?"}
    C -- "no: wall" --> L["loseLife"]
    C -- yes --> D{"isCrash<br>own body or obstacle?"}
    D -- yes --> L
    D -- no --> E["eatItem<br>food, golden apple or booster"]
    E --> F["moveSnake<br>move, and grow if it ate"]
    F --> G["afterEating<br>score, level up, win check"]
    L --> H{"lives left?"}
    H -- yes --> R["respawn at the start<br>3-2-1 countdown"]
    H -- no --> O["finishGame(LOSE)<br>save best score"]
```

### Main data structure

```mermaid
classDiagram
    class Game {
        int state, mode
        int score, lives, level
        int bestScore[2]
        int width, height
        int **map
        Snake snake
        float timer, speedTimer, goldenTimer
        Particle particles[64]
        Popup popups[8]
        Sounds sounds
        Textures textures
    }
    class Snake {
        int *x
        int *y
        int length
        int dirX, dirY
    }
    class map {
        int[height][width]
        EMPTY / FOOD / BOOSTER
        OBSTACLE / GOLDEN
    }
    Game *-- Snake
    Game *-- map : malloc
```

- `map` is a 2D array made with `malloc`; each cell holds what is on it (empty, food, booster, obstacle or golden apple). The snake is not stored in the map; its segments are kept in the `x` and `y` arrays of `Snake`.
- Particles and floating texts are fixed-size arrays inside `Game`, not global variables.

### Design notes

- **One state object:** all game data lives in one `Game` struct that is passed by pointer, so there are no global variables.
- **Dynamic memory:** the map (`int **`) and the snake's segment arrays are made with `malloc` to fit the chosen size, and freed when the player goes back to the menu or quits.
- **Steady movement:** the snake moves on a timer; time left over from one step carries into the next, so the speed stays steady at any frame rate.
- **2-key input buffer:** up to two W/A/S/D presses are queued, so quick turns (like a fast U-turn) are not lost.
- **Fallbacks:** if the font or an image is missing, the game uses Raylib's default font or shapes drawn in code instead of crashing.

### Values you can change

All of these are `#define`s at the top of `game.h`, so they are easy to change in the walkthrough video:

| Constant | Value | Meaning |
| --- | --- | --- |
| `MOVE_TIME` | 0.15 s | time per step at level 1 (smaller = faster) |
| `WIN_SCORE` | 20 | points needed to win in Classic mode |
| `BOOST_TIME` / `BOOST_FACTOR` | 3 s / 1.5x | Speed Booster time and speed |
| `SHRINK_AMOUNT` | 3 | segments removed by the Size Reducer |
| `START_LIVES` | 1 | lives at the start |
| `FOODS_PER_LEVEL` | 5 | apples needed for the next level |
| `GOLDEN_CHANCE` / `GOLDEN_POINTS` | 1 in 4 / 3 | golden apple chance and points |
| `OBSTACLE_RATE` | 50 | about 1 obstacle per 50 cells at the start |
| `LEVEL_SPEEDUP` / `MIN_MOVE_TIME` | 0.008 s / 0.09 s | faster per level / fastest possible step |
| `GOLDEN_TIME` | 6 s | seconds before a golden apple disappears |
| `INVINCIBLE_TIME` | 2 s | shield against obstacles after losing a life |
| `MUSIC_VOLUME` | 0.35 | background music volume (0 to 1) |

### Other notes

- The walkthrough video is longer than 10 minutes because the game has many extra features; the instructor said a 15 to 20 minute walkthrough is acceptable.
