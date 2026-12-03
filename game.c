// game.c - game rules: start and end of a round, best scores, boosters, lives, levels, every step

#include <stdio.h>      // snprintf, fopen, fscanf, fprintf
#include <stdlib.h>     // malloc, free, rand
#include <math.h>       // ceilf
#include "game.h"

// ==================== Starting and ending a round ====================

// show a message on screen for MESSAGE_TIME seconds (e.g. "Speed Up!")
static void showMessage(Game *g, const char *text)
{
    snprintf(g->message, sizeof(g->message), "%s", text);   // copy the text into message
    g->messageTimer = MESSAGE_TIME;
}

// put the snake back at the start (length 3, in the middle, moving right)
static void resetSnake(Game *g)
{
    g->snake.length = 3;
    g->snake.dirX = 1;
    g->snake.dirY = 0;
    for (int i = 0; i < g->snake.length; i++)
    {
        g->snake.x[i] = g->width / 2 - i;
        g->snake.y[i] = g->height / 2;
    }
    g->snake.queueCount = 0;
    g->snake.prevTailX = g->snake.x[2];     // the tail is not moving yet
    g->snake.prevTailY = g->snake.y[2];
    g->snake.tailDirX = 1;
    g->snake.tailDirY = 0;
    g->timer = 0;
}

// start a new round with the same map size: clear the map, reset all values, place the items
static void resetGame(Game *g)
{
    for (int y = 0; y < g->height; y++)
        for (int x = 0; x < g->width; x++)
            g->map[y][x] = EMPTY;

    resetSnake(g);

    g->score = 0;
    g->state = PLAYING;
    g->timer = 0;
    g->lives = START_LIVES;
    g->speedTimer = 0;
    g->message[0] = '\0';               // clear the message
    g->messageTimer = 0;
    g->level = 1;
    g->applesEaten = 0;
    g->goldenEaten = 0;
    g->newBest = 0;
    g->paused = 0;
    g->countdown = COUNTDOWN_TIME;      // start with a 3-2-1 countdown
    PlaySound(g->sounds.eat);           // beep for "3"

    // remove the golden apple and all effects
    g->goldenTimer = 0;
    g->invincibleTimer = 0;
    g->shakeTimer = 0;
    g->flashTimer = 0;
    g->heartPop = 0;
    for (int i = 0; i < MAX_PARTICLES; i++)
        g->particles[i].life = 0;
    for (int i = 0; i < MAX_POPUPS; i++)
        g->popups[i].life = 0;

    // obstacles first, then the apple and the booster
    int obstacleCount = g->width * g->height / OBSTACLE_RATE;
    for (int i = 0; i < obstacleCount; i++)
        placeItem(g, OBSTACLE);
    placeItem(g, FOOD);
    placeItem(g, BOOSTER);
}

// Enter on the start menu: work out the cell size, allocate memory for the chosen size, then start
void startGame(Game *g)
{
    // cell size: the map must fit in the 600x600 area, with BOARD_MARGIN around it for the border
    int space = BOARD - 2 * BOARD_MARGIN;
    if (g->width > g->height)
        g->cell = space / g->width;
    else
        g->cell = space / g->height;

    // center the map in the area
    g->offsetX = (SCREEN_W - g->width * g->cell) / 2;
    g->offsetY = HUD_H + (BOARD - g->height * g->cell) / 2;

    g->map = createMap(g->width, g->height);

    // the snake can never be longer than the whole map
    g->snake.x = malloc(g->width * g->height * sizeof(int));
    g->snake.y = malloc(g->width * g->height * sizeof(int));

    resetGame(g);
}

// free all the memory from malloc (the map and the snake)
void freeGame(Game *g)
{
    if (g->map == NULL)                 // game not started yet: nothing to free
        return;
    freeMap(g->map, g->height);
    free(g->snake.x);
    free(g->snake.y);
    g->map = NULL;
}

// ==================== Best scores (saved in a file) ====================

// read both best scores from HIGHSCORE_FILE (two numbers: Classic and Endless)
// if the file does not exist yet (first time playing), the best scores stay 0
static void loadHighScores(Game *g)
{
    FILE *file = fopen(HIGHSCORE_FILE, "r");
    if (file == NULL)
        return;
    if (fscanf(file, "%d %d", &g->bestScore[CLASSIC], &g->bestScore[ENDLESS]) != 2)
    {
        g->bestScore[CLASSIC] = 0;      // the file is damaged: start again from 0
        g->bestScore[ENDLESS] = 0;
    }
    fclose(file);
}

// write both best scores into HIGHSCORE_FILE (replaces the old content)
static void saveHighScores(Game *g)
{
    FILE *file = fopen(HIGHSCORE_FILE, "w");
    if (file == NULL)
        return;                         // could not create the file: just don't save
    fprintf(file, "%d %d\n", g->bestScore[CLASSIC], g->bestScore[ENDLESS]);
    fclose(file);
}

// program start: set the default values and show the start menu
void initGame(Game *g)
{
    g->map = NULL;
    g->width = DEFAULT_W;
    g->height = DEFAULT_H;
    g->mode = CLASSIC;
    g->state = MENU;
    g->menuSelected = 0;
    g->menuError = "";
    g->musicOn = 1;                     // background music is on from the start
    g->musicTrack = MUSIC_NONE;
    loadHighScores(g);                  // best scores from earlier games
}

// ==================== Boosters and lives ====================

// a booster was eaten: rand() decides the type, then apply its effect
static void applyBooster(Game *g)
{
    int type = rand() % 3;

    if (type == SPEED_BOOST)
    {
        g->speedTimer = BOOST_TIME;
        showMessage(g, "Speed Up!");
    }
    else if (type == SIZE_REDUCER)
    {
        g->snake.length -= SHRINK_AMOUNT;
        if (g->snake.length < MIN_LENGTH)
            g->snake.length = MIN_LENGTH;
        // the tail jumps straight to its new position (no sliding this step)
        g->snake.prevTailX = g->snake.x[g->snake.length - 1];
        g->snake.prevTailY = g->snake.y[g->snake.length - 1];
        segmentDir(g, g->snake.length - 1, g->snake.length - 2,
                   &g->snake.tailDirX, &g->snake.tailDirY);
        showMessage(g, "Shrink!");
    }
    else    // EXTRA_LIFE
    {
        g->lives++;
        g->heartPop = HEART_POP_TIME;   // the new heart pops in the top bar
        spawnBurst(g, g->snake.x[0], g->snake.y[0], NEON_PINK);         // pink burst at the head
        addPopup(g, g->snake.x[0], g->snake.y[0], "+1 LIFE", NEON_PINK);
        showMessage(g, "Extra Life!");
    }
}

// the round is over (state = WIN or LOSE): save a new best score for this mode
static void finishGame(Game *g, int state)
{
    g->state = state;
    g->endTimer = 0;                    // start the end-screen animation
    if (g->score > g->bestScore[g->mode])
    {
        g->bestScore[g->mode] = g->score;
        g->newBest = 1;
        saveHighScores(g);              // keep the new record for next time
    }
}

// crash: lose a life
// lives left: go back to the start position; no lives left: the game is lost
static void loseLife(Game *g)
{
    PlaySound(g->sounds.crash);
    spawnBurst(g, g->snake.x[0], g->snake.y[0], NEON_PINK);    // burst at the head
    g->lives--;
    if (g->lives <= 0)
    {
        startCrashEffect(g);                    // game over: screen shake + red flash
        finishGame(g, LOSE);
    }
    else
    {
        g->flashTimer = FLASH_TIME;             // respawn: only a red flash, no shake
        resetSnake(g);
        g->speedTimer = 0;
        g->invincibleTimer = INVINCIBLE_TIME;   // short invincibility after respawning
        g->countdown = COUNTDOWN_TIME;          // 3-2-1 again, so the player has time to react
        showMessage(g, "Lost a life!");
    }
}

// ==================== Levels and the golden apple ====================

// level up: add obstacles and show "Level 2!"
static void levelUp(Game *g)
{
    g->level++;
    PlaySound(g->sounds.levelUp);
    for (int i = 0; i < LEVEL_OBSTACLES; i++)
        placeItem(g, OBSTACLE);

    char text[32];
    snprintf(text, sizeof(text), "Level %d!", g->level);
    showMessage(g, text);
}

// level up when the score is high enough
// "while", not "if": a golden apple (+3) can skip past a level
static void checkLevelUp(Game *g)
{
    while (g->level < g->score / FOODS_PER_LEVEL + 1)
        levelUp(g);
}

// remove the golden apple from the map (time is up)
static void removeGolden(Game *g)
{
    for (int y = 0; y < g->height; y++)
        for (int x = 0; x < g->width; x++)
            if (g->map[y][x] == GOLDEN)
                g->map[y][x] = EMPTY;
    g->goldenTimer = 0;
}

// seconds per step: faster at higher levels, and faster again with the speed booster
float getMoveTime(Game *g)
{
    float moveTime = MOVE_TIME - (g->level - 1) * LEVEL_SPEEDUP;
    if (moveTime < MIN_MOVE_TIME)
        moveTime = MIN_MOVE_TIME;
    if (g->speedTimer > 0)              // speed booster: BOOST_FACTOR times faster
        moveTime = moveTime / BOOST_FACTOR;
    return moveTime;
}

// ==================== One step of the snake ====================

// where the head goes next; returns 0 if the head would leave the map (hit the wall)
static int nextHeadPosition(Game *g, int *x, int *y)
{
    Snake *s = &g->snake;
    *x = s->x[0] + s->dirX;
    *y = s->y[0] + s->dirY;
    if (*x < 0 || *x >= g->width || *y < 0 || *y >= g->height)
        return 0;
    return 1;
}

// does moving the head to (x, y) crash into an obstacle or the snake's own body?
// grow = 1 if the snake eats an apple this step (then the tail does not move away)
static int isCrash(Game *g, int x, int y, int grow)
{
    Snake *s = &g->snake;

    // obstacles do not count while invincible (the body and the walls still do)
    if (g->map[y][x] == OBSTACLE && g->invincibleTimer <= 0)
        return 1;

    // when the snake does not grow, the tail moves away, so the tail cell does not count
    int checkLength = s->length;
    if (!grow)
        checkLength = s->length - 1;
    for (int i = 0; i < checkLength; i++)
        if (s->x[i] == x && s->y[i] == y)
            return 1;
    return 0;
}

// eat the item on (x, y): add points, play a sound, show effects, remove it from the map
static void eatItem(Game *g, int x, int y, int item)
{
    if (item == FOOD)
    {
        g->score++;
        g->applesEaten++;
        PlaySound(g->sounds.eat);
        spawnBurst(g, x, y, NEON_RED);          // red particle burst
        addPopup(g, x, y, "+1", NEON_YELLOW);   // "+1" floats up
    }
    else if (item == GOLDEN)
    {
        g->score += GOLDEN_POINTS;
        g->goldenEaten++;
        PlaySound(g->sounds.golden);
        g->goldenTimer = 0;
        spawnBurst(g, x, y, GOLD_COLOR);
        addPopup(g, x, y, "+3", GOLD_COLOR);
    }
    else if (item == BOOSTER)
    {
        PlaySound(g->sounds.booster);
    }
    else
    {
        // nothing to eat (an empty cell, or an obstacle while invincible)
        return;
    }
    g->map[y][x] = EMPTY;                       // the eaten item disappears from the map
}

// move every segment one cell forward and put the head on (x, y); grow = 1 adds one segment
static void moveSnake(Game *g, int x, int y, int grow)
{
    Snake *s = &g->snake;

    // remember where the tail was (it is drawn sliding from there)
    // save it before "length + 1", otherwise an unused cell is read
    int oldTailX = s->x[s->length - 1];
    int oldTailY = s->y[s->length - 1];

    if (grow)
        s->length++;

    // from the tail to the head: every segment takes the place of the one in front of it
    for (int i = s->length - 1; i > 0; i--)
    {
        s->x[i] = s->x[i - 1];
        s->y[i] = s->y[i - 1];
    }
    s->x[0] = x;
    s->y[0] = y;

    // tail: remember which cell it slides from and to (after eating, the tail stays still)

    s->prevTailX = oldTailX;
    s->prevTailY = oldTailY;
    int last = s->length - 1;
    if (s->x[last] != oldTailX || s->y[last] != oldTailY)
        neighborDir(oldTailX, oldTailY, s->x[last], s->y[last], &s->tailDirX, &s->tailDirY);
}

// after eating (the snake has already moved): win check, new items, level up, booster effect
static void afterEating(Game *g, int item)
{
    if (item == FOOD || item == GOLDEN)
    {
        // enough points: win (only in Classic; Endless has no win score)
        if (g->mode == CLASSIC && g->score >= WIN_SCORE)
        {
            finishGame(g, WIN);         // the victory jingle starts from updateMusic
            return;
        }
        if (item == FOOD)
        {
            placeItem(g, FOOD);
            // no golden apple yet: 1 in GOLDEN_CHANCE chance to place one
            if (g->goldenTimer <= 0 && rand() % GOLDEN_CHANCE == 0)
            {
                placeItem(g, GOLDEN);
                g->goldenTimer = GOLDEN_TIME;
            }
        }
        checkLevelUp(g);
    }
    else if (item == BOOSTER)
    {
        applyBooster(g);                // rand() decides which booster
        placeItem(g, BOOSTER);
    }
}

// =================== move the snake one step: =========================

// 1. where does the head go?  2. does it crash?  3. eat  4. move  5. after eating

static void stepGame(Game *g)
{
    takeQueuedDirection(&g->snake);                 // the turn actually happens here

    int x, y;
    if (!nextHeadPosition(g, &x, &y))               // hit the wall
    {
        loseLife(g);
        return;
    }

    int item = g->map[y][x];                        // what is on the next cell
    int grow = (item == FOOD || item == GOLDEN);    // both kinds of apple make the snake longer

    if (isCrash(g, x, y, grow))                     // obstacle or own body
    {
        loseLife(g);
        return;
    }

    eatItem(g, x, y, item);
    moveSnake(g, x, y, grow);
    afterEating(g, item);
}

// ==================== Every frame ====================

// one frame of playing: pause, input, countdown, timers, moving
static void updatePlaying(Game *g)
{
    // ------------- P: pause / resume -----------------
    if (IsKeyPressed(KEY_P))
        g->paused = !g->paused;

    // paused: only the pause-screen keys work
    if (g->paused)
    {
        if (IsKeyPressed(KEY_R))
            resetGame(g);               // restart this round (also ends the pause)
        else if (IsKeyPressed(KEY_M))
        {
            freeGame(g);                // back to the start menu (free the map first)
            g->paused = 0;
            g->state = MENU;
        }
        return;
    }

    // W/A/S/D works even during the countdown
    handleInput(g);

    // 3-2-1 countdown: the snake waits
    if (g->countdown > 0)
    {
        int before = (int)ceilf(g->countdown);          // number on screen: 3, 2 or 1
        g->countdown -= GetFrameTime();
        if (g->countdown <= 0)
        {
            showMessage(g, "GO!");
            PlaySound(g->sounds.levelUp);
        }
        else if ((int)ceilf(g->countdown) != before)    // the number changed: beep
        {
            PlaySound(g->sounds.eat);
        }
        return;
    }

    // count down all the timers
    float dt = GetFrameTime();
    if (g->speedTimer > 0)
        g->speedTimer -= dt;
    if (g->messageTimer > 0)
        g->messageTimer -= dt;
    if (g->invincibleTimer > 0)
        g->invincibleTimer -= dt;
    if (g->goldenTimer > 0)             // the golden apple disappears when its time is up
    {
        g->goldenTimer -= dt;
        if (g->goldenTimer <= 0)
            removeGolden(g);
    }
    updateEffects(g, dt);               // particles, floating text, shake, flash

    
    g->timer += dt;                     // move one step when enough time has passed
    float moveTime = getMoveTime(g);    // speed depends on the level and the booster
    if (g->timer >= moveTime)
    {
        g->timer -= moveTime;           // keep leftover time for the next step
        if (g->timer > moveTime)        // after a long freeze, don't take several steps at once
            g->timer = 0;
        stepGame(g);
    }
}

// runs every frame: update the current screen; returns 1 to quit
int updateGame(Game *g)
{
    // ------------ N: background music on / off -------------

    if (IsKeyPressed(KEY_N))
        toggleMusic(g);
    updateMusic(g);

    if (g->state == MENU)
    {
        updateMenu(g);
    }
    else if (g->state == PLAYING)
    {
        updatePlaying(g);
    }
    else    // LOSE or WIN
    {
        updateEffects(g, GetFrameTime());   // let shake and particles finish on the end screen
        g->endTimer += GetFrameTime();      // drives the end-screen animation

        // win: fireworks bursting at random cells
        if (g->state == WIN && rand() % 8 == 0)
        {
            Color colors[4] = { NEON_PINK, NEON_CYAN, NEON_YELLOW, NEON_PURPLE };
            spawnBurst(g, rand() % g->width, rand() % g->height, colors[rand() % 4]);
        }

        //------------- R: play again -----------------------

        if (IsKeyPressed(KEY_R))
            resetGame(g);

        //------------ M: back to the start -----------------

        if (IsKeyPressed(KEY_M))
        {
            freeGame(g);
            g->state = MENU;
        }

#ifndef PLATFORM_WEB

        // ----------- Q: quit the program --------------------

        if (IsKeyPressed(KEY_Q))
            return 1;
#endif
    }
    return 0;
}