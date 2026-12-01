// draw.c — drawing functions and opening the window
// AI disclosure: written with help from AI tools (Claude / Claude Code); see README.md.

#include <stdlib.h>   // rand
#include <math.h>     // sinf, cosf, ceilf, fmodf
#include "game.h"

// ================= Drawing =================

// draw text with the game font. VT323 is drawn FONT_SCALE times bigger (it looks smaller) and
//   moved up a little so it stays centered on the same line as Raylib's default font
void drawGameText(Game *g, const char *text, float x, float y, float size, Color color)
{
    if (!g->textures.hasFont)
    {
        DrawText(text, x, y, size, color);
        return;
    }
    float bigSize = size * FONT_SCALE;
    DrawTextEx(g->textures.font, text, (Vector2){ x, y - (bigSize - size) / 2 }, bigSize, 1, color);
}

// width of a text in pixels, measured with the same font and size as drawGameText
int measureGameText(Game *g, const char *text, float size)
{
    if (!g->textures.hasFont)
        return MeasureText(text, size);
    return (int)MeasureTextEx(g->textures.font, text, size * FONT_SCALE, 1).x;
}

// draw text centered horizontally
static void drawCenterText(Game *g, const char *text, int y, int size, Color color)
{
    int textWidth = measureGameText(g, text, size);
    drawGameText(g, text, (SCREEN_W - textWidth) / 2, y, size, color);
}

// glowing text: draw a few semi-transparent copies around it as the "glow", then the text itself
static void drawNeonText(Game *g, const char *text, int y, int size, Color color)
{
    int textWidth = measureGameText(g, text, size);
    int x = (SCREEN_W - textWidth) / 2;
    Color glow = Fade(color, 0.3f * color.a / 255.0f);   // the glow fades together with the text
    drawGameText(g, text, x - 2, y, size, glow);
    drawGameText(g, text, x + 2, y, size, glow);
    drawGameText(g, text, x, y - 2, size, glow);
    drawGameText(g, text, x, y + 2, size, glow);
    drawGameText(g, text, x, y, size, color);
}

// direction → rotation angle (images face right, other directions are rotated)
//   right 0°, down 90°, left 180°, up 270° (screen y grows downwards, so angles go clockwise)
static float directionToAngle(int dx, int dy)
{
    if (dx == 1)  return 0;
    if (dy == 1)  return 90;
    if (dx == -1) return 180;
    return 270;
}

// draw an image on cell (x, y), with rotation; flip = 1 mirrors it horizontally. Without an image,
//   draw a colored block
// x and y are floats: the image can be drawn between two cells (e.g. 3.5), so the snake can slide
//   smoothly
//   w, h: image width and height in cells (e.g. 1.5 = 1.5 times a cell)
void drawSpriteSize(Game *g, Texture2D texture, float x, float y, float angle, int flip,
                    float w, float h, Color fallback)
{
    float cell = g->cell;
    float left = g->offsetX + x * cell;
    float top  = g->offsetY + y * cell;

    if (texture.id == 0)       // no image yet: draw a colored block
    {
        DrawRectangleRec((Rectangle){ left + 2, top + 2, cell - 4, cell - 4 }, fallback);
        return;
    }

    Rectangle source = { 0, 0, texture.width, texture.height };      // the whole image
    if (flip)
        // negative width = mirrored horizontally
        source.width = -source.width;
    // drawn at the cell center
    Rectangle dest = { left + cell / 2, top + cell / 2, w * cell, h * cell };
    Vector2 origin = { w * cell / 2, h * cell / 2 };                  // rotate around the center
    DrawTexturePro(texture, source, dest, origin, angle, WHITE);
}

// normal drawing: same width and height, scale = how many times bigger
static void drawSprite(Game *g, Texture2D texture, float x, float y, float angle, int flip,
                       float scale, Color fallback)
{
    drawSpriteSize(g, texture, x, y, angle, flip, scale, scale, fallback);
}

// corner rotation. corner.png connects right and bottom; rotated 90° it connects bottom and left,
//   and so on
static float cornerAngle(int ax, int ay, int bx, int by)
{
    int right = (ax == 1  || bx == 1);
    int left  = (ax == -1 || bx == -1);
    int down  = (ay == 1  || by == 1);
    int up    = (ay == -1 || by == -1);

    if (right && down) return 0;
    if (down && left)  return 90;
    if (left && up)    return 180;
    if (up && right)   return 270;
    return 0;
}

// turn progress 0 ~ 1 into "slow - fast - slow", so turning the head looks natural
static float smoothStep(float p)
{
    if (p < 0) p = 0;
    if (p > 1) p = 1;
    return p * p * (3 - 2 * p);
}

// turn smoothly from angle a to angle b (p goes from 0 to 1), the shorter way round
static float turnAngle(float a, float b, float p)
{
    float diff = b - a;
    while (diff > 180)  diff -= 360;
    while (diff < -180) diff += 360;
    return a + diff * smoothStep(p);
}

// draw one body segment: use the directions towards the head (ax, ay) and towards the tail (bx,
//   by) to choose straight or corner
static void drawBodyPiece(Game *g, int x, int y, int ax, int ay, int bx, int by, Color color)
{
    Textures *t = &g->textures;
    if (ax == -bx && ay == -by)           // opposite directions → straight
    {
        float angle = 0;                  // horizontal
        if (ax == 0)
            angle = 90;                   // vertical
        // exactly 1 cell long (segments don't overlap their patterns), thickness scaled by
        //   SNAKE_SCALE
        drawSpriteSize(g, t->body, x, y, angle, 0, 1, SNAKE_SCALE, color);
    }
    else                                  // otherwise → corner
    {
        Texture2D piece = t->corner;
        if (piece.id == 0)                // no corner image yet: use the straight piece
            piece = t->body;
        drawSprite(g, piece, x, y, cornerAngle(ax, ay, bx, by), 0, SNAKE_SCALE, color);
    }
}

// draw a sliding segment (head or tail): from cell (fromX, fromY), p cells in direction (dx, dy)
static void drawSliding(Game *g, Texture2D texture, int fromX, int fromY, int dx, int dy, float p,
                        float angle, float scale, Color color)
{
    drawSprite(g, texture, fromX + dx * p, fromY + dy * p, angle, 0, scale, color);
}

// draw the snake (smooth version)
// body segments stay in their cells; only the head and tail slide between two cells depending on
//   how far this step has gone.
//   This makes the snake crawl continuously instead of jumping cell by cell.
static void drawSnake(Game *g)
{
    Snake *s = &g->snake;
    Textures *t = &g->textures;

    // speed boost: yellow blocks when there is no image
    Color bodyColor = NEON_CYAN;
    if (g->speedTimer > 0)
        bodyColor = NEON_YELLOW;

    // progress of this step: 0 = previous step just finished, 1 = next step about to happen
    float p = g->timer / getMoveTime(g);
    if (p > 1 || g->state != PLAYING)     // game over: stop in the middle of the cell
        p = 1;

    // the snake images are bigger than a cell and overlap, so draw from tail to head: pieces
    //   nearer the head are drawn later, on top

    // 1. put a body piece under the cell the tail is entering (otherwise there is a gap between
    //   tail and body)
    int last = s->length - 1;
    int tailMoving = (s->prevTailX != s->x[last] || s->prevTailY != s->y[last]);
    if (tailMoving)
    {
        int ax, ay;
        segmentDir(g, last, last - 1, &ax, &ay);
        drawBodyPiece(g, s->x[last], s->y[last], ax, ay, -s->tailDirX, -s->tailDirY, bodyColor);
    }

    // 2. tail: slides in from the previous cell; at a corner it turns in the second half of the
    //   step, so it already faces the next segment when it leaves the corner cell
    int nx, ny;
    segmentDir(g, last, last - 1, &nx, &ny);     // direction from the tail cell to the next segment
    float tailAngle = turnAngle(directionToAngle(s->tailDirX, s->tailDirY),
                                directionToAngle(nx, ny), p * 2 - 1);
    if (tailMoving)
        drawSliding(g, t->tail, s->prevTailX, s->prevTailY, s->tailDirX, s->tailDirY, p,
                    tailAngle, SNAKE_SCALE, NEON_PURPLE);
    else    // just ate: the tail does not move this step
        drawSprite(g, t->tail, s->x[last], s->y[last], tailAngle, 0, SNAKE_SCALE, NEON_PURPLE);

    // 3. body: from the second-to-last segment to segment 1 (all centered in their cells, not
    //   moving)
    for (int i = last - 1; i >= 1; i--)
    {
        int ax, ay, bx, by;
        segmentDir(g, i, i - 1, &ax, &ay);   // direction towards the head
        segmentDir(g, i, i + 1, &bx, &by);   // direction towards the tail
        drawBodyPiece(g, s->x[i], s->y[i], ax, ay, bx, by, bodyColor);
    }

    // 4. head: slides from segment 1 towards segment 0; turns smoothly. Drawn last so it is on top
    // uses the direction actually moved, not the key just pressed, so the head doesn't turn early
    int dx, dy, oldDx, oldDy;
    segmentDir(g, 1, 0, &dx, &dy);           // direction of this step
    segmentDir(g, 2, 1, &oldDx, &oldDy);     // direction of the previous step
    float angle = turnAngle(directionToAngle(oldDx, oldDy), directionToAngle(dx, dy), p * 2);
    drawSliding(g, t->head, s->x[1], s->y[1], dx, dy, p, angle, HEAD_SCALE, NEON_PINK);

    // speed boost: yellow outline around the head
    if (g->speedTimer > 0)
    {
        Rectangle box = { g->offsetX + (s->x[1] + dx * p) * g->cell,
                          g->offsetY + (s->y[1] + dy * p) * g->cell, g->cell, g->cell };
        DrawRectangleLinesEx(box, 1, NEON_YELLOW);
    }
}

// draw one metal plate (one cell) in code: base color + light top-left edge + dark bottom-right
//   edge + four rivets
static void drawMetalPlate(Game *g, int x, int y)
{
    int c = g->cell;
    int left = g->offsetX + x * c;
    int top  = g->offsetY + y * c;

    DrawRectangle(left, top, c, c, PLATE_COLOR);
    DrawLine(left, top + 1, left + c, top + 1, PLATE_LIGHT);            // top highlight
    DrawLine(left + 1, top, left + 1, top + c, PLATE_LIGHT);            // left highlight
    DrawLine(left, top + c - 1, left + c, top + c - 1, PLATE_DARK);     // bottom shadow
    DrawLine(left + c - 1, top, left + c - 1, top + c, PLATE_DARK);     // right shadow

    // only draw rivets when the cell is big enough, otherwise they get crowded
    if (c >= 24)
    {
        float r = c / 16.0f + 1;   // rivet radius
        int d = c / 6;             // rivet distance from the corner
        DrawCircle(left + d,     top + d,     r, RIVET_COLOR);
        DrawCircle(left + c - d, top + d,     r, RIVET_COLOR);
        DrawCircle(left + d,     top + c - d, r, RIVET_COLOR);
        DrawCircle(left + c - d, top + c - d, r, RIVET_COLOR);
    }
}

// glowing energy lines: the grid slowly gets brighter and darker over time
static void drawEnergyGrid(Game *g)
{
    // sinf gives -1 ~ 1, so the transparency moves between 0.2 and 0.5
    float glow = 0.35f + 0.15f * sinf(GetTime() * 2);
    Color line = Fade(NEON_GREEN, glow);   // green energy lines to match the green floor

    int right  = g->offsetX + g->width * g->cell;
    int bottom = g->offsetY + g->height * g->cell;

    for (int x = 0; x <= g->width; x++)        // vertical lines
    {
        int px = g->offsetX + x * g->cell;
        DrawLine(px, g->offsetY, px, bottom, line);
    }
    for (int y = 0; y <= g->height; y++)       // horizontal lines
    {
        int py = g->offsetY + y * g->cell;
        DrawLine(g->offsetX, py, right, py, line);
    }
}

// the three options on the start menu (width, height, mode): the selected one glows, the others
//   are dim
static void drawMenuRows(Game *g, int firstY, int gap, int size)
{
    const char *modeName = "Classic";
    if (g->mode == ENDLESS)
        modeName = "Endless";

    const char *rows[3];
    rows[0] = TextFormat("Width:  < %d >", g->width);
    rows[1] = TextFormat("Height: < %d >", g->height);
    rows[2] = TextFormat("Mode:   < %s >", modeName);

    for (int i = 0; i < 3; i++)
    {
        if (i == g->menuSelected)
            drawNeonText(g, rows[i], firstY + i * gap, size, NEON_CYAN);   // the selected one glows
        else
            drawCenterText(g, rows[i], firstY + i * gap, size, DIM_TEXT);
    }
}

// mode description
static const char *modeHint(Game *g)
{
    if (g->mode == CLASSIC)
        return "Reach 20 points to win";
    return "No win score: beat your best";
}

// draw the start menu
static void drawMenu(Game *g)
{
    // with a cover image: the title and key hints are already in the image, only the changing text
    //   is written into the middle panel
    if (g->textures.cover.id > 0)
    {
        Texture2D cover = g->textures.cover;
        Rectangle source = { 0, 0, cover.width, cover.height };
        Rectangle dest = { 0, 0, SCREEN_W, SCREEN_H };            // fill the whole screen
        DrawTexturePro(cover, source, dest, (Vector2){ 0, 0 }, 0, WHITE);

        drawMenuRows(g, 252, 38, 24);
        drawCenterText(g, TextFormat("Best score: %d", g->bestScore[g->mode]), 372, 16, NEON_CYAN);
        drawCenterText(g, modeHint(g), 398, 16, NEON_PURPLE);
        drawCenterText(g, g->menuError, 428, 16, NEON_RED);
        return;
    }

    // no cover image: draw it in code
    drawNeonText(g, "NEON SNAKE", 80, 60, NEON_PINK);
    drawMenuRows(g, 230, 60, 30);
    drawCenterText(g, modeHint(g), 420, 20, NEON_PURPLE);
    drawCenterText(g, TextFormat("Best score: %d", g->bestScore[g->mode]), 445, 20, NEON_CYAN);
    drawCenterText(g, g->menuError, 470, 20, NEON_RED);

    drawCenterText(g, TextFormat("Map size: %d - %d", MIN_SIZE, MAX_SIZE), 540, 20, DIM_TEXT);
    drawCenterText(g, "UP/DOWN: select   LEFT/RIGHT or 0-9: change", 570, 20, DIM_TEXT);
    drawNeonText(g, "ENTER: start", 600, 20, NEON_YELLOW);
}

// golden apple: a "breathing" golden glow, small stars circling it, and a timer ring that
//   shrinks as the time runs out; blinks when about to disappear
static void drawGoldenApple(Game *g, int x, int y)
{
    // less than 2 seconds left: blink
    if (g->goldenTimer < 2 && (int)(g->goldenTimer * 8) % 2 == 0)
        return;

    float cx = g->offsetX + (x + 0.5f) * g->cell;     // cell center (pixels)
    float cy = g->offsetY + (y + 0.5f) * g->cell;
    float pulse = 0.5f + 0.5f * sinf(GetTime() * 6);  // moves between 0 and 1

    DrawCircle(cx, cy, g->cell * (0.55f + 0.1f * pulse), Fade(GOLD_COLOR, 0.25f + 0.2f * pulse));
    drawSprite(g, g->textures.apple, x, y, 0, 0, 1.1f, GOLD_COLOR);   // apple drawn a bit bigger

    // timer ring: starts at the top and goes clockwise; the part left = the time left
    float left = g->goldenTimer / GOLDEN_TIME;                         // 1 → 0
    DrawRing((Vector2){ cx, cy }, g->cell * 0.62f, g->cell * 0.7f,
             -90, -90 + 360 * left, 32, GOLD_COLOR);

    // two small stars (diamonds) circling the apple
    float angle = GetTime() * 3;
    for (int i = 0; i < 2; i++)
    {
        float a = angle + i * 3.14159f;
        Vector2 star = { cx + cosf(a) * g->cell * 0.55f, cy + sinf(a) * g->cell * 0.55f };
        DrawPoly(star, 4, g->cell * 0.1f, 45, GOLD_COLOR);
    }
}

// background behind the map (seen around its edges): a slowly scrolling neon grid
//   and twinkling stars
static void drawBackground(void)
{
    // grid: vertical lines stay still, horizontal lines scroll down 12 pixels per second
    Color line = Fade(NEON_PURPLE, 0.3f);
    for (int x = 0; x <= SCREEN_W; x += 40)
        DrawLine(x, HUD_H, x, SCREEN_H, line);
    float offset = fmodf(GetTime() * 12, 40);           // 0 ~ 40, then starts again
    for (float y = HUD_H + offset; y < SCREEN_H; y += 40)
        DrawLine(0, y, SCREEN_W, y, line);

    // stars: fixed "random-looking" positions from simple arithmetic (no rand(), so they
    //   stay in the same place every frame), each twinkling at its own rhythm
    for (int i = 0; i < 40; i++)
    {
        int x = (i * 97) % SCREEN_W;
        int y = HUD_H + (i * 53 + 17) % (SCREEN_H - HUD_H);
        float alpha = 0.6f + 0.4f * sinf(GetTime() * 2 + i);       // 0.2 ~ 1
        Color color = NEON_CYAN;
        if (i % 2 == 0)
            color = NEON_PINK;
        DrawCircle(x, y, 4, Fade(color, 0.25f * alpha));          // soft glow
        DrawRectangle(x - 1, y - 1, 3, 3, Fade(color, alpha));     // the star itself
    }
}

// floor: use floor.png if it exists, otherwise draw metal plates in code
static void drawFloor(Game *g)
{
    for (int y = 0; y < g->height; y++)
    {
        for (int x = 0; x < g->width; x++)
        {
            if (g->textures.floor.id > 0)
                drawSprite(g, g->textures.floor, x, y, 0, 0, 1, PLATE_COLOR);
            else
                drawMetalPlate(g, x, y);
        }
    }
}

// warning lights on an obstacle: the two red lamps on top of obstacle.png blink one after the
//   other, like the lights at a railway crossing
static void drawObstacleLights(Game *g, int x, int y)
{
    if (g->textures.obstacle.id == 0)          // no image: no lamps to light up
        return;

    float left = g->offsetX + x * g->cell;
    float top = g->offsetY + y * g->cell;
    // wave goes -1 ~ 1: the left lamp shines while it is above 0, the right one while below 0
    float wave = sinf(GetTime() * 5);
    float lampA = 0, lampB = 0;
    if (wave > 0)
        lampA = wave;
    else
        lampB = -wave;

    // lamp positions measured on obstacle.png (as a fraction of the image size)
    DrawCircle(left + 0.20f * g->cell, top + 0.20f * g->cell, g->cell * 0.11f,
               Fade(NEON_RED, 0.6f * lampA));
    DrawCircle(left + 0.76f * g->cell, top + 0.16f * g->cell, g->cell * 0.11f,
               Fade(NEON_RED, 0.6f * lampB));
}

// food, obstacles, boosters and the golden apple
static void drawItems(Game *g)
{
    Textures *t = &g->textures;
    for (int y = 0; y < g->height; y++)
    {
        for (int x = 0; x < g->width; x++)
        {
            if (g->map[y][x] == FOOD)
                drawSprite(g, t->apple, x, y, 0, 0, 1, NEON_RED);
            else if (g->map[y][x] == OBSTACLE)
            {
                drawSprite(g, t->obstacle, x, y, 0, 0, 1, NEON_ORANGE);
                drawObstacleLights(g, x, y);
            }
            else if (g->map[y][x] == BOOSTER)
                drawSprite(g, t->booster, x, y, 0, 0, 1, NEON_PURPLE);
            else if (g->map[y][x] == GOLDEN)
                drawGoldenApple(g, x, y);
        }
    }
}

// map border: neon purple (stands out against the green floor), with a soft glow around it
static void drawBorder(Game *g)
{
    Rectangle frame = { g->offsetX - 3, g->offsetY - 3,
                        g->width * g->cell + 6, g->height * g->cell + 6 };
    Rectangle glow  = { frame.x - 3, frame.y - 3, frame.width + 6, frame.height + 6 };
    DrawRectangleLinesEx(glow, 3, Fade(NEON_PURPLE, 0.3f));
    DrawRectangleLinesEx(frame, 2, NEON_PURPLE);
}

// a heart made of two circles and a triangle; (x, y) is the center, size is its width
static void drawHeart(float x, float y, float size, Color color)
{
    float r = size / 4;
    DrawCircle(x - r, y - r / 2, r, color);                          // left bump
    DrawCircle(x + r, y - r / 2, r, color);                          // right bump
    DrawTriangle((Vector2){ x - size / 2, y - r / 4 },               // bottom point
                 (Vector2){ x, y + size / 2 },
                 (Vector2){ x + size / 2, y - r / 4 }, color);
}

// lives as hearts, starting at x (center of the first heart), centered on height y
//   more than 4 lives: one heart and "x 5"
//   the newest heart "pops" (grows and shrinks back) right after an extra life
static void drawLives(Game *g, float x, float y)
{
    float pop = 1 + 0.6f * (g->heartPop / HEART_POP_TIME);           // 1.6 → 1
    if (g->lives > 4)
    {
        drawHeart(x, y, 16 * pop, NEON_PINK);
        drawGameText(g, TextFormat("x %d", g->lives), x + 14, y - 9, 18, NEON_PINK);
        return;
    }
    for (int i = 0; i < g->lives; i++)
    {
        float scale = 1;
        if (i == g->lives - 1)
            scale = pop;
        drawHeart(x + i * 22, y, 16 * scale, NEON_PINK);
    }
}

// a small timer bar in the top bar: label, then a bar that shrinks from full to empty
//   left = how much time is left (1 = full, 0 = empty)
static void drawTimerBar(Game *g, const char *label, float left, int x, int y, Color color)
{
    drawGameText(g, label, x, y, 18, color);
    Rectangle bar = { x + measureGameText(g, label, 18) + 10, y + 4, 110, 10 };
    DrawRectangleRec(bar, Fade(color, 0.2f));                                  // empty part
    DrawRectangleRec((Rectangle){ bar.x, bar.y, bar.width * left, bar.height }, color);
    DrawRectangleLinesEx(bar, 1, color);
}

// top bar, two rows with a neon line underneath, plus the current message
//   row 1: score, best score, level
//   row 2: lives (hearts), speed / shield timer bar, pause key
static void drawHud(Game *g)
{
    // row 1
    if (g->mode == CLASSIC)       // Classic shows the goal, Endless has none
        drawGameText(g, TextFormat("Score: %d / %d", g->score, WIN_SCORE), 10, 8, 18, NEON_CYAN);
    else
        drawGameText(g, TextFormat("Score: %d", g->score), 10, 8, 18, NEON_CYAN);

    // best score: turns pink with "NEW!" as soon as this round beats the saved record
    int best = g->bestScore[g->mode];
    if (g->score > best)
        drawGameText(g, TextFormat("Best: %d NEW!", g->score), 230, 8, 18, NEON_PINK);
    else
        drawGameText(g, TextFormat("Best: %d", best), 230, 8, 18, NEON_CYAN);

    drawGameText(g, TextFormat("Level: %d", g->level), 430, 8, 18, NEON_YELLOW);

    // row 2
    drawGameText(g, "Lives:", 10, 33, 18, NEON_PINK);
    drawLives(g, 10 + measureGameText(g, "Lives:", 18) + 18, 42);

    // how long the speed boost or the invincibility after a respawn still lasts
    if (g->speedTimer > 0)
        drawTimerBar(g, "Speed", g->speedTimer / BOOST_TIME, 230, 33, NEON_YELLOW);
    else if (g->invincibleTimer > 0 && g->countdown <= 0)
        drawTimerBar(g, "Shield", g->invincibleTimer / INVINCIBLE_TIME, 230, 33, NEON_CYAN);
    int pauseX = SCREEN_W - 10 - measureGameText(g, "P: Pause", 18);   // right-aligned
    drawGameText(g, "P: Pause", pauseX, 33, 18, DIM_TEXT);

    DrawLine(0, HUD_H - 1, SCREEN_W, HUD_H - 1, Fade(NEON_PINK, 0.5f));

    if (g->messageTimer > 0)
        drawNeonText(g, g->message, HUD_H + 20, 30, NEON_YELLOW);
}

// limit a value to 0 ~ 1 (used for animation progress)
static float clamp01(float v)
{
    if (v < 0) return 0;
    if (v > 1) return 1;
    return v;
}

// small icon in front of a stat row: an image if there is one, otherwise a colored square
static void drawStatIcon(Texture2D texture, int x, int y, Color color, float alpha)
{
    Rectangle dest = { x, y, 22, 22 };
    if (texture.id > 0)
    {
        Rectangle source = { 0, 0, texture.width, texture.height };
        DrawTexturePro(texture, source, dest, (Vector2){ 0, 0 }, 0, Fade(WHITE, alpha));
    }
    else
    {
        DrawRectangle(x + 5, y + 5, 12, 12, Fade(color, alpha));
    }
}

// one line of the end-screen stats: icon, label, and a value that counts up from 0
//   progress (0 ~ 1) = how far the count-up animation has gone
static void drawStatRow(Game *g, Texture2D icon, const char *label, int value, int y, Color color,
                        float alpha, float progress)
{
    drawStatIcon(icon, 145, y - 1, color, alpha);
    drawGameText(g, label, 178, y, 20, Fade(DIM_TEXT, alpha));
    const char *text = TextFormat("%d", (int)(value * progress + 0.5f));
    drawGameText(g, text, 455 - measureGameText(g, text, 20), y, 20, Fade(color, alpha));
}

// L-shaped neon brackets on the four corners of a rectangle (a cyberpunk "frame" look)
static void drawCornerBrackets(Rectangle r, float length, float thick, Color color)
{
    float right = r.x + r.width, bottom = r.y + r.height;
    DrawRectangleRec((Rectangle){ r.x, r.y, length, thick }, color);                 // top-left
    DrawRectangleRec((Rectangle){ r.x, r.y, thick, length }, color);
    DrawRectangleRec((Rectangle){ right - length, r.y, length, thick }, color);      // top-right
    DrawRectangleRec((Rectangle){ right - thick, r.y, thick, length }, color);
    DrawRectangleRec((Rectangle){ r.x, bottom - thick, length, thick }, color);      // bottom-left
    DrawRectangleRec((Rectangle){ r.x, bottom - length, thick, length }, color);
    // bottom-right
    DrawRectangleRec((Rectangle){ right - length, bottom - thick, length, thick }, color);
    DrawRectangleRec((Rectangle){ right - thick, bottom - length, thick, length }, color);
}

// a key shown as a small button, e.g. [R] Restart
static void drawKeyButton(Game *g, const char *key, const char *word, int centerX, int y,
                          Color color, float alpha)
{
    int width = 112, height = 30;
    Rectangle box = { centerX - width / 2, y, width, height };
    DrawRectangleRec(box, Fade(color, 0.12f * alpha));
    DrawRectangleLinesEx(box, 1, Fade(color, 0.8f * alpha));
    const char *text = TextFormat("%s %s", key, word);
    int textX = centerX - measureGameText(g, text, 18) / 2;
    drawGameText(g, key, textX, y + 6, 18, Fade(color, alpha));                     // the key glows
    int wordX = textX + measureGameText(g, key, 18) + measureGameText(g, " ", 18);
    drawGameText(g, word, wordX, y + 6, 18, Fade(WHITE, alpha));
}

// a neon panel: dark background, faint scanlines, thin border and corner brackets
static void drawNeonPanel(Rectangle panel, Color color)
{
    DrawRectangleRec(panel, Fade(BG_COLOR, 0.95f));
    for (int y = panel.y; y < panel.y + panel.height; y += 3)        // faint scanlines
        DrawLine(panel.x, y, panel.x + panel.width, y, Fade(BLACK, 0.25f));
    DrawRectangleLinesEx(panel, 1, Fade(color, 0.5f));
    drawCornerBrackets(panel, 26, 4, color);
}

// pause screen: a neon panel with the current round and the keys
static void drawPauseScreen(Game *g)
{
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.6f));
    drawNeonPanel((Rectangle){ 100, 190, 400, 300 }, NEON_CYAN);

    // title: its size slowly "breathes" between 40 and 44
    float pulse = 0.5f + 0.5f * sinf(GetTime() * 4);
    int size = 40 + (int)(4 * pulse);
    drawNeonText(g, "PAUSED", 232 - size / 2, size, NEON_CYAN);
    DrawLine(140, 268, 460, 268, Fade(NEON_CYAN, 0.5f));             // divider

    // the current round
    Texture2D none = { 0 };
    drawStatRow(g, none, "Score", g->score, 286, WHITE, 1, 1);
    drawStatRow(g, none, "Best", g->bestScore[g->mode], 318, NEON_CYAN, 1, 1);
    drawStatRow(g, none, "Level", g->level, 350, NEON_YELLOW, 1, 1);

    DrawLine(140, 386, 460, 386, Fade(NEON_CYAN, 0.5f));             // divider
    drawKeyButton(g, "P", "Resume", 175, 402, NEON_CYAN, 1);
    drawKeyButton(g, "R", "Restart", 300, 402, NEON_PURPLE, 1);
    drawKeyButton(g, "M", "Menu", 425, 402, NEON_PINK, 1);

    if (g->musicOn)
        drawCenterText(g, "N: Music ON", 452, 18, DIM_TEXT);
    else
        drawCenterText(g, "N: Music OFF", 452, 18, DIM_TEXT);
}

// end screen: an animated neon panel with the result, this round's stats and the keys
//   0.0 ~ 0.35 s: the panel grows from the center
//   0.3 ~ 0.6 s: the text fades in
//   0.4 ~ 1.2 s: the numbers count up from 0
static void drawEndScreen(Game *g)
{
    float t = g->endTimer;
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.7f * clamp01(t / 0.3f)));

    const char *title = "GAME OVER";
    Color color = NEON_RED;
    if (g->state == WIN)
    {
        title = "YOU WIN!";
        color = NEON_YELLOW;
        drawEffects(g);         // fireworks on top of the dark layer
    }

    // panel: grows from the center ("ease out": fast at first, slow at the end)
    float grow = clamp01(t / 0.35f);
    grow = 1 - (1 - grow) * (1 - grow);
    Rectangle full = { 100, 140, 400, 400 };
    Rectangle panel = { 300 - full.width / 2 * grow, 340 - full.height / 2 * grow,
                        full.width * grow, full.height * grow };
    drawNeonPanel(panel, color);

    float alpha = clamp01((t - 0.3f) / 0.3f);      // text fade-in
    if (alpha <= 0)
        return;
    float count = clamp01((t - 0.4f) / 0.8f);      // number count-up

    // title: its size slowly "breathes" between 44 and 48
    float pulse = 0.5f + 0.5f * sinf(GetTime() * 4);
    int size = 44 + (int)(4 * pulse);
    drawNeonText(g, title, 188 - size / 2, size, Fade(color, alpha));
    DrawLine(140, 232, 460, 232, Fade(color, 0.5f * alpha));          // divider

    // this round's stats
    Textures *tx = &g->textures;
    Texture2D none = { 0 };
    drawStatRow(g, none, "Score", g->score, 250, WHITE, alpha, count);
    drawStatRow(g, none, "Best", g->bestScore[g->mode], 282, NEON_CYAN, alpha, count);
    drawStatRow(g, none, "Level", g->level, 314, NEON_YELLOW, alpha, count);
    drawStatRow(g, tx->body, "Length", g->snake.length, 346, NEON_PURPLE, alpha, count);
    drawStatRow(g, tx->apple, "Apples", g->applesEaten, 378, NEON_RED, alpha, count);
    DrawCircle(156, 421, 13, Fade(GOLD_COLOR, 0.35f * alpha));        // golden glow behind the icon
    drawStatRow(g, tx->apple, "Golden apples", g->goldenEaten, 410, GOLD_COLOR, alpha, count);

    // new best score: blinks after the numbers finish counting
    if (g->newBest && count >= 1 && (int)(GetTime() * 3) % 2 == 0)
        drawNeonText(g, "NEW BEST!", 444, 24, NEON_PINK);

    DrawLine(140, 478, 460, 478, Fade(color, 0.5f * alpha));          // divider
#ifdef PLATFORM_WEB
    // web version: a browser page cannot be closed by the game, so there is no Quit button
    drawKeyButton(g, "R", "Restart", 237, 494, NEON_CYAN, alpha);
    drawKeyButton(g, "M", "Menu", 362, 494, NEON_PURPLE, alpha);
#else
    drawKeyButton(g, "R", "Restart", 175, 494, NEON_CYAN, alpha);
    drawKeyButton(g, "M", "Menu", 300, 494, NEON_PURPLE, alpha);
    drawKeyButton(g, "Q", "Quit", 425, 494, NEON_PINK, alpha);
#endif
}

// 3-2-1 countdown in the middle of the map: each number starts big and shrinks while fading
static void drawCountdown(Game *g)
{
    int number = (int)ceilf(g->countdown);              // 3, 2 or 1
    float part = g->countdown - (number - 1);           // 1 → 0 during each second
    int size = 70 + (int)(50 * part);
    Color color = Fade(NEON_CYAN, 0.3f + 0.7f * part);
    drawNeonText(g, TextFormat("%d", number), HUD_H + BOARD / 2 - size / 2, size, color);
}

// draw the game screen, from the bottom layer to the top layer
static void drawPlaying(Game *g)
{
    drawBackground();
    drawFloor(g);
    drawEnergyGrid(g);
    drawItems(g);
    drawBorder(g);

    // invincible: the snake blinks (switches between drawn / hidden every 0.1 s)
    if (g->invincibleTimer <= 0 || (int)(g->invincibleTimer * 10) % 2 == 0)
        drawSnake(g);

    drawEffects(g);     // particles, floating text, red flash
    drawHud(g);

    if (g->countdown > 0 && g->state == PLAYING)
        drawCountdown(g);

    if (g->paused)
        drawPauseScreen(g);
    if (g->state != PLAYING)
        drawEndScreen(g);
}

// draw everything: first on a fixed 600x660 "canvas", then scale it to fit the window
void drawGame(Game *g, RenderTexture2D canvas)
{
    // 1. draw on the canvas (all coordinates assume 600x660, no matter the window size)
    BeginTextureMode(canvas);
    ClearBackground(BG_COLOR);      // dark purple-black background
    if (g->state == MENU)
        drawMenu(g);
    else
        drawPlaying(g);
    EndTextureMode();

    // 2. scale factor: how much width and height can each grow; use the smaller one so nothing is
    //   stretched or cut off
    float scaleX = (float)GetScreenWidth() / SCREEN_W;
    float scaleY = (float)GetScreenHeight() / SCREEN_H;
    float scale = scaleX;
    if (scaleY < scale)
        scale = scaleY;

    // 3. size and position of the scaled canvas (centered in the window)
    float drawW = SCREEN_W * scale;
    float drawH = SCREEN_H * scale;
    // negative height: the canvas is stored upside down and must be flipped back
    Rectangle source = { 0, 0, SCREEN_W, -SCREEN_H };
    Rectangle dest = { (GetScreenWidth() - drawW) / 2, (GetScreenHeight() - drawH) / 2,
                       drawW, drawH };

    // screen shake: move the whole picture a few pixels in a random direction, less and less
    //   towards the end
    if (g->shakeTimer > 0)
    {
        int power = (int)(SHAKE_POWER * g->shakeTimer / SHAKE_TIME) + 1;
        dest.x += (rand() % (2 * power + 1) - power) * scale;
        dest.y += (rand() % (2 * power + 1) - power) * scale;
    }

    // 4. draw the canvas onto the window
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(canvas.texture, source, dest, (Vector2){ 0, 0 }, 0, WHITE);
    EndDrawing();
}

// open the window: resizable, and never bigger than the screen at the start
void openWindow(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);   // allow resizing
    InitWindow(SCREEN_W, SCREEN_H, "Neon Snake");
    SetWindowMinSize(SCREEN_W / 2, SCREEN_H / 2);

#ifndef PLATFORM_WEB
    // desktop only: if the screen is not tall enough, shrink the window to fit (leave room for
    //   the Dock and title bar). The web version always uses the 600x660 canvas on the page.
    int maxH = GetMonitorHeight(GetCurrentMonitor()) - 150;
    if (SCREEN_H > maxH)
        SetWindowSize(SCREEN_W * maxH / SCREEN_H, maxH);
#endif

    SetTargetFPS(60);
}
