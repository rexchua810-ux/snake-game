// game.h - shared by all files: constants, colors, structs, and the functions each .c file provides

#ifndef GAME_H      // include guard: the contents are only read once per .c file
#define GAME_H
#include "raylib.h"

// ==================== Screen size ====================

#define SCREEN_W     600                // window width
#define HUD_H        60                 // height of the top bar (score, lives, level)
#define BOARD        600                // area for the map (600x600)
#define SCREEN_H     (HUD_H + BOARD)    // window height: top bar + map area
#define BOARD_MARGIN 10                 // pixels left around the map for the border

// ==================== Game values ====================

#define MOVE_TIME      0.15f   // seconds per step (smaller = faster)
#define WIN_SCORE      20      // reach 20 points to win (Classic mode)
#define OBSTACLE_RATE  50      // about 1 obstacle per 50 cells at the start
#define SAFE_DISTANCE  4       // no obstacles within 4 cells of the snake's head
#define BOOST_TIME     3.0f    // seconds the speed boost lasts
#define BOOST_FACTOR   1.5f    // the speed boost makes the snake this many times faster
#define SHRINK_AMOUNT  3       // segments removed by the size reducer
#define MIN_LENGTH     3       // shortest possible snake length
#define START_LIVES    1       // lives at the start
#define MESSAGE_TIME   1.5f    // seconds a message stays on screen
#define COUNTDOWN_TIME 3.0f    // 3-2-1 countdown at the start and after losing a life
#define SNAKE_SCALE    1.5f    // snake body size compared with one cell (bigger = thicker)
#define HEAD_SCALE     1.0f    // snake head size compared with one cell

// ==================== Levels ====================

#define FOODS_PER_LEVEL 5       // level up every 5 points
#define LEVEL_SPEEDUP   0.008f  // each level waits 0.008 s less per step (faster)
#define MIN_MOVE_TIME   0.09f   // fastest allowed speed
#define LEVEL_OBSTACLES 1       // 1 more obstacle every level

// ==================== Golden apple ====================

#define GOLDEN_CHANCE 4         // 1 in 4 chance of a golden apple after eating an apple
#define GOLDEN_TIME   6.0f      // seconds before the golden apple disappears
#define GOLDEN_POINTS 3         // points for a golden apple

// ==================== Game-feel effects ====================

#define INVINCIBLE_TIME 2.0f    // seconds of invincibility (against obstacles) after losing a life
#define SHAKE_TIME      0.3f    // seconds the screen shakes after a crash
#define SHAKE_POWER     8       // maximum shake in pixels
#define FLASH_TIME      0.3f    // seconds of the red flash
#define HEART_POP_TIME  0.5f    // seconds the new heart "pops" in the top bar
#define MAX_PARTICLES   64      // maximum particles on screen
#define BURST_COUNT     16      // particles per burst
#define PARTICLE_LIFE   0.6f    // seconds a particle lives
#define MAX_POPUPS      8       // maximum floating texts on screen (+1, +3)
#define POPUP_LIFE      0.8f    // seconds a floating text lives
#define MUSIC_VOLUME    0.35f   // background music volume (0 ~ 1)

// ==================== Font ====================

#define FONT_FILE  "assets/VT323-Regular.ttf"   // pixel font
#define FONT_SCALE 1.4f                         // VT323 looks smaller than Raylib's default font

// ==================== Saved records ====================

#define HIGHSCORE_FILE "highscore.txt"          // best scores of Classic and Endless are saved here

// ==================== Map size ====================

#define MIN_SIZE  5             // smallest map size
#define MAX_SIZE  30            // largest map size
#define DEFAULT_W 15            // default map width
#define DEFAULT_H 12            // default map height

// ==================== Cyberpunk colors ====================

#define BG_COLOR    (Color){ 12, 6, 28, 255 }      // background, pause panel
#define NEON_PINK   (Color){ 255, 45, 200, 255 }   // title, hearts, lives, NEW BEST
#define NEON_CYAN   (Color){ 0, 240, 255, 255 }    // score, menu highlight, pause screen
#define NEON_GREEN  (Color){ 0, 255, 170, 255 }    // energy grid on the floor
#define NEON_PURPLE (Color){ 170, 80, 255, 255 }   // map border, mode hint, Menu button
#define NEON_YELLOW (Color){ 255, 230, 0, 255 }    // level, messages, "+1", speed boost
#define NEON_RED    (Color){ 255, 50, 80, 255 }    // apples, errors, red flash
#define NEON_ORANGE (Color){ 255, 140, 0, 255 }    // obstacles (backup color)
#define GOLD_COLOR  (Color){ 255, 200, 40, 255 }   // golden apple glow
#define DIM_TEXT    (Color){ 120, 100, 160, 255 }  // less important text, key hints

// ==================== Metal floor colors ====================

#define PLATE_COLOR (Color){ 16, 46, 34, 255 }     // floor plate (dark green metal)
#define PLATE_LIGHT (Color){ 30, 74, 56, 255 }     // plate highlight (top-left edge)
#define PLATE_DARK  (Color){ 6, 22, 15, 255 }      // plate shadow (bottom-right edge)
#define RIVET_COLOR (Color){ 52, 104, 82, 255 }    // rivets in the plate corners

// ==================== Music tracks ====================

#define MUSIC_NONE -1           // no music playing
#define MUSIC_MENU  0           // start menu
#define MUSIC_GAME  1           // playing
#define MUSIC_WIN   2           // win jingle
#define MUSIC_LOSE  3           // game-over jingle

// ==================== Map cells ====================

#define EMPTY    0              // nothing on the cell
#define FOOD     1              // apple
#define OBSTACLE 2              // obstacle
#define BOOSTER  3              // booster
#define GOLDEN   4              // golden apple

// ==================== Game states ====================

#define PLAYING 0               // playing a round
#define LOSE    1               // game over screen
#define WIN     2               // win screen
#define MENU    3               // start menu

// ==================== Game modes ====================

#define CLASSIC 0               // reach WIN_SCORE points to win
#define ENDLESS 1               // no win score: play until you lose and beat your best

// ==================== Booster types ====================

#define SPEED_BOOST  0          // faster for BOOST_TIME seconds
#define SIZE_REDUCER 1          // removes SHRINK_AMOUNT segments
#define EXTRA_LIFE   2          // +1 life

// ==================== Structs ====================

// snake data
typedef struct {
    int *x;                     // x of every segment (malloc), x[0] is the head
    int *y;                     // y of every segment (malloc)
    int length;                 // current number of segments
    int dirX, dirY;             // moving direction (the direction of the last real step)

    // key queue: two quick key presses within one step are both used, in order
    int queueX[2], queueY[2];
    int queueCount;

    // smooth movement: the tail slides from its old cell when drawn
    int prevTailX, prevTailY;   // the cell the tail was in last step
    int tailDirX, tailDirY;     // direction the tail slides this step

} Snake;

// one particle (the small squares that burst out when something is eaten)
typedef struct {
    float x, y;                 // position (pixels)
    float vx, vy;               // velocity (pixels per second)
    float life;                 // seconds left; 0 = not in use
    Color color;

} Particle;

// floating text (e.g. the "+1" that rises when an apple is eaten)
typedef struct {
    float x, y;                 // position (pixels)
    float life;                 // seconds left; 0 = not in use
    char text[8];
    Color color;

} Popup;

// all sound effects and music (made in code)
typedef struct {
    Sound eat;                  // eat an apple
    Sound booster;              // eat a booster
    Sound crash;                // crash
    Sound levelUp;              // level up
    Sound golden;               // eat a golden apple
    Sound menuMusic;            // start menu music (slow and calm, looped)
    Sound gameMusic;            // in-game music (fast, looped)
    Sound winMusic;             // short victory jingle (played once)
    Sound loseMusic;            // short game-over jingle (played once)

} Sounds;

// all images (pixel art sprites) and the font
typedef struct {
    Texture2D head;             // snake head (drawn facing right)
    Texture2D body;             // straight body piece (drawn horizontally)
    Texture2D corner;           // body corner (drawn connecting right and bottom)
    Texture2D tail;             // snake tail (drawn moving right, tip on the left)
    Texture2D apple;            // apple
    Texture2D booster;          // booster
    Texture2D obstacle;         // obstacle
    Texture2D floor;            // floor (optional; if missing, the code draws metal plates)
    Texture2D cover;            // start menu cover image (the code writes the menu text on it)
    Font font;                  // game font (VT323), or Raylib's default font if missing
    int hasFont;                // 1 = font loaded from the assets folder (unload at the end)

} Textures;

// all game data lives here, grouped by topic
typedef struct {
    // ----- game state -----
    int state;                  // PLAYING / LOSE / WIN / MENU
    int mode;                   // CLASSIC / ENDLESS
    int score;                  // current score
    int lives;                  // lives left
    int level;                  // current level
    int paused;                 // 1 = paused
    int applesEaten;            // apples eaten this round (for the end screen)
    int goldenEaten;            // golden apples eaten this round
    int bestScore[2];           // best score of each mode (saved in HIGHSCORE_FILE)
    int newBest;                // 1 = this round set a new best score
    float endTimer;             // seconds since the round ended (end-screen animation)

    // ----- map -----
    int **map;                  // 2D array from malloc, NULL before the game starts
    int width, height;          // map size (in cells)
    int cell;                   // size of one cell (pixels)
    int offsetX, offsetY;       // where the map is drawn in the window (centered)

    // ----- snake -----
    Snake snake;

    // ----- timers (seconds) -----
    float timer;                // time collected toward the next step
    float speedTimer;           // speed boost left
    float goldenTimer;          // golden apple left (0 = no golden apple)
    float invincibleTimer;      // invincibility left
    float messageTimer;         // message left on screen
    float countdown;            // 3-2-1 countdown left (0 = the snake is moving)
    char message[32];           // message text (copied in)

    // ----- start menu -----
    int menuSelected;           // selected row (0 width, 1 height, 2 mode)
    const char *menuError;      // error text

    // ----- effects -----
    float shakeTimer;           // screen shake left
    float flashTimer;           // red flash left
    float heartPop;             // heart pop animation left (after an extra life)
    Particle particles[MAX_PARTICLES];  // fixed-size arrays inside Game (not global variables)
    Popup popups[MAX_POPUPS];

    // ----- assets -----
    Sounds sounds;
    Textures textures;
    int musicOn;                // 1 = background music on
    int musicTrack;             // track playing now (MUSIC_MENU, MUSIC_GAME, ... or MUSIC_NONE)

} Game;

// ==================== Functions shared between files ====================
// （1）Only functions used by another file are listed here.
// （2）Helper functions used inside a single file are marked "static" in that file.

// map.c: the map (created with malloc) and placing items with rand()
int **createMap(int width, int height);
void freeMap(int **map, int height);
void placeItem(Game *g, int type);
void neighborDir(int ax, int ay, int bx, int by, int *dx, int *dy);
void segmentDir(Game *g, int i, int j, int *dx, int *dy);

// game.c: game rules (starting, every step, boosters, lives, levels)
void initGame(Game *g);
void startGame(Game *g);
void freeGame(Game *g);
float getMoveTime(Game *g);
int updateGame(Game *g);        // returns 1 when the player quits

// input.c: keyboard input
void updateMenu(Game *g);
void handleInput(Game *g);
void takeQueuedDirection(Snake *s);

// assets.c: sounds made in code, images and font from the assets folder
void loadSounds(Sounds *s);
void unloadSounds(Sounds *s);
void loadTextures(Textures *t);
void unloadTextures(Textures *t);

// draw.c: drawing and the window
void openWindow(void);
void drawGame(Game *g, RenderTexture2D canvas);
void drawGameText(Game *g, const char *text, float x, float y, float size, Color color);
int measureGameText(Game *g, const char *text, float size);

// effects.c: particles, floating text, shake, flash, background music
void spawnBurst(Game *g, int cellX, int cellY, Color color);
void addPopup(Game *g, int cellX, int cellY, const char *text, Color color);
void startCrashEffect(Game *g);
void updateEffects(Game *g, float dt);
void drawEffects(Game *g);
void updateMusic(Game *g);
void toggleMusic(Game *g);

#endif