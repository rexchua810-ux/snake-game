#include <stdlib.h>     // malloc, free, rand, abs
#include "game.h"

// ===================== Map memory =====================

//create a map with height rows and width cells using malloc
int **createMap(int width, int height)
{
    int **map = malloc(height * sizeof(int *));     // one pointer for each row
    for (int y = 0; y < height; y++)
        map[y] = malloc(width * sizeof(int));       // the cells of one row
    return map;
}

//free the map: first every row, then the row array itself
void freeMap(int **map, int height)
{
    for (int y = 0; y < height; y++)
        free(map[y]);
    free(map);
}

// ===================== Directions =====================

//direction from cell a to cell b
void neighborDir(int ax, int ay, int bx, int by, int *dx, int *dy)
{
    *dx = bx - ax;
    *dy = by - ay;
}

//direction from segment i to segment j of the snake
void segmentDir(Game *g, int i, int j, int *dx, int *dy)
{
    Snake *s = &g->snake;
    neighborDir(s->x[i], s->y[i], s->x[j], s->y[j], dx, dy);
}

// ==================== Placing items ====================

// 1 if the snake is on cell (x, y)
static int isOnSnake(Snake *s, int x, int y)
{
    for (int i = 0; i < s->length; i++)
        if (s->x[i] == x && s->y[i] == y)
            return 1;
    return 0;
}

// 1 if any of the 8 cells around (x, y) already has an obstacle
static int hasObstacleNearby(Game *g, int x, int y)
{
    for (int dy = -1; dy <= 1; dy++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            int nx = x + dx, ny = y + dy;
            if (nx < 0 || nx >= g->width || ny < 0 || ny >= g->height)
                continue;               // outside the map
            if (g->map[ny][nx] == OBSTACLE)
                return 1;
        }
    }
    return 0;
}

//  1 if this type of item may be placed on (x, y)
static int isValidSpot(Game *g, int x, int y, int type)
{
    // every item: the cell must be empty and not on the snake
    if (g->map[y][x] != EMPTY || isOnSnake(&g->snake, x, y))
        return 0;

    // obstacles have extra rules, to keep the game fair
    if (type == OBSTACLE)
    {
        if (y == g->height / 2)         // not on the row where the snake starts
            return 0;
        int distance = abs(x - g->snake.x[0]) + abs(y - g->snake.y[0]);
        if (distance < SAFE_DISTANCE)   // not near the snake's head
            return 0;

        // never next to a wall or another obstacle (not even diagonally): no dead ends
        if (x == 0 || x == g->width - 1 || y == 0 || y == g->height - 1)
            return 0;
        if (hasObstacleNearby(g, x, y))
            return 0;
    }
    return 1;
}

// put an item on a random valid cell
// count the valid cells first, then pick one (never gets stuck, even when the map is full)
void placeItem(Game *g, int type)
{
    // pass 1: count how many cells are valid
    int count = 0;
    for (int y = 0; y < g->height; y++)
        for (int x = 0; x < g->width; x++)
            if (isValidSpot(g, x, y, type))
                count++;

    if (count == 0)                     // none available: place nothing
        return;

    // pass 2: pick the target-th valid cell
    int target = rand() % count;
    for (int y = 0; y < g->height; y++)
    {
        for (int x = 0; x < g->width; x++)
        {
            if (isValidSpot(g, x, y, type))
            {
                if (target == 0)
                {
                    g->map[y][x] = type;
                    return;
                }
                target--;
            }
        }
    }
}