#include "game.h"

// ==================== Start menu ====================

// 1）edit a number: digits, Backspace, LEFT / RIGHT
static int editNumber(int value)
{
    // read every digit typed this frame
    int c = GetCharPressed();
    while (c > 0)
    {
        if (c >= '0' && c <= '9')
        {
            value = value * 10 + (c - '0');
            if (value > 99)             // more than two digits: start again from this digit
                value = c - '0';
        }
        c = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE))
        value = value / 10;
    if (IsKeyPressed(KEY_RIGHT))
        value++;
    if (IsKeyPressed(KEY_LEFT) && value > 0)
        value--;
    return value;
}

// 2）keys on the start menu: choose a row, change it, Enter to start
void updateMenu(Game *g)
{
    // move between rows (0 width, 1 height, 2 mode)
    if (IsKeyPressed(KEY_UP) && g->menuSelected > 0)
        g->menuSelected--;
    if (IsKeyPressed(KEY_DOWN) && g->menuSelected < 2)
        g->menuSelected++;

    // change the selected row
    if (g->menuSelected == 0)
        g->width = editNumber(g->width);
    else if (g->menuSelected == 1)
        g->height = editNumber(g->height);
    else if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT))
        g->mode = 1 - g->mode;          // 0 becomes 1, 1 becomes 0

    // 3）Enter: start if the size is 5 ~ 30
    if (IsKeyPressed(KEY_ENTER))
    {
        if (g->width < MIN_SIZE || g->width > MAX_SIZE ||
            g->height < MIN_SIZE || g->height > MAX_SIZE)
            g->menuError = "Size must be 5 - 30";
        else
        {
            g->menuError = "";
            startGame(g);
        }
    }
}

// ==================== Snake control ====================

// 1）add a direction to the queue
static void setDirection(Game *g, int dx, int dy)
{
    Snake *s = &g->snake;
    int lastX = s->dirX, lastY = s->dirY;   // the direction to compare with
    if (s->queueCount > 0)
    {
        lastX = s->queueX[s->queueCount - 1];
        lastY = s->queueY[s->queueCount - 1];
    }

    if (dx == lastX && dy == lastY)         // same direction
        return;
    if (dx == -lastX && dy == -lastY)       // U-turn: the snake would hit itself
        return;
    if (s->queueCount >= 2)                 // the queue is full
        return;

    s->queueX[s->queueCount] = dx;
    s->queueY[s->queueCount] = dy;
    s->queueCount++;
}

// 2）take one direction from the queue
void takeQueuedDirection(Snake *s)
{
    if (s->queueCount == 0)
        return;
    s->dirX = s->queueX[0];
    s->dirY = s->queueY[0];
    s->queueX[0] = s->queueX[1];            // move the second key to the front
    s->queueY[0] = s->queueY[1];
    s->queueCount--;
}

// 3）W/A/S/D: turn the snake
void handleInput(Game *g)
{
    if (IsKeyPressed(KEY_W)) setDirection(g, 0, -1);    // up
    if (IsKeyPressed(KEY_S)) setDirection(g, 0, 1);     // down
    if (IsKeyPressed(KEY_A)) setDirection(g, -1, 0);    // left
    if (IsKeyPressed(KEY_D)) setDirection(g, 1, 0);     // right
}