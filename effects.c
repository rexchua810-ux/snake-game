// effects.c - particles and floating text when eating, shake and flash on a crash, music

#include <stdio.h>      // snprintf
#include <stdlib.h>     // rand
#include <math.h>       // sinf, cosf
#include "game.h"

// ==================== Particles and floating text ====================

// burst particles at a cell 
void spawnBurst(Game *g, int cellX, int cellY, Color color)
{
    float centerX = g->offsetX + (cellX + 0.5f) * g->cell;     // cell center (pixels)
    float centerY = g->offsetY + (cellY + 0.5f) * g->cell;

    int made = 0;
    for (int i = 0; i < MAX_PARTICLES && made < BURST_COUNT; i++)
    {
        Particle *p = &g->particles[i];
        if (p->life > 0)                    // slot in use: skip it
            continue;

        float angle = (rand() % 360) * 3.14159f / 180;     // random direction (in radians)
        float speed = 60 + rand() % 120;                    // random speed: 60 ~ 180 pixels/s
        p->x = centerX;
        p->y = centerY;
        p->vx = cosf(angle) * speed;
        p->vy = sinf(angle) * speed;
        p->life = PARTICLE_LIFE;
        p->color = color;
        made++;
    }
}

// float a short text up from a cell (e.g. "+1")
void addPopup(Game *g, int cellX, int cellY, const char *text, Color color)
{
    for (int i = 0; i < MAX_POPUPS; i++)
    {
        Popup *p = &g->popups[i];
        if (p->life > 0)
            continue;
        p->x = g->offsetX + (cellX + 0.5f) * g->cell;
        p->y = g->offsetY + cellY * g->cell;
        p->life = POPUP_LIFE;
        snprintf(p->text, sizeof(p->text), "%s", text);
        p->color = color;
        return;                             // one is enough: stop here
    }
}

// ==================== Crash effects ====================

// game over: start the screen shake and the red flash
void startCrashEffect(Game *g)
{
    g->shakeTimer = SHAKE_TIME;
    g->flashTimer = FLASH_TIME;
}

// ==================== Every frame ====================

// update the effects: particles move, floating text rises, timers count down
void updateEffects(Game *g, float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        Particle *p = &g->particles[i];
        if (p->life <= 0)
            continue;
        p->x += p->vx * dt;                 // position += velocity * time
        p->y += p->vy * dt;
        p->vx *= 0.92f;                     // slow down a little (like air resistance)
        p->vy *= 0.92f;
        p->life -= dt;
    }

    for (int i = 0; i < MAX_POPUPS; i++)
    {
        Popup *p = &g->popups[i];
        if (p->life <= 0)
            continue;
        p->y -= 40 * dt;                    // rises 40 pixels per second
        p->life -= dt;
    }

    if (g->shakeTimer > 0)
        g->shakeTimer -= dt;
    if (g->flashTimer > 0)
        g->flashTimer -= dt;
    if (g->heartPop > 0)
        g->heartPop -= dt;
}

// draw particles and floating text: the less time left, the more transparent
void drawEffects(Game *g)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        Particle *p = &g->particles[i];
        if (p->life <= 0)
            continue;
        float alpha = p->life / PARTICLE_LIFE;          // 1 -> 0
        float size = 3 + 3 * alpha;                     // smaller and smaller
        DrawRectangle(p->x - size / 2, p->y - size / 2, size, size, Fade(p->color, alpha));
    }

    for (int i = 0; i < MAX_POPUPS; i++)
    {
        Popup *p = &g->popups[i];
        if (p->life <= 0)
            continue;
        float alpha = p->life / POPUP_LIFE;
        int width = measureGameText(g, p->text, 22);
        drawGameText(g, p->text, p->x - width / 2, p->y, 22, Fade(p->color, alpha));
    }

    // red flash: cover the whole screen with red that slowly fades
    if (g->flashTimer > 0)
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(NEON_RED, 0.4f * g->flashTimer / FLASH_TIME));
}

// ==================== Background music ====================

// the Sound of a music track
static Sound trackSound(Game *g, int track)
{
    if (track == MUSIC_MENU)
        return g->sounds.menuMusic;
    if (track == MUSIC_GAME)
        return g->sounds.gameMusic;
    if (track == MUSIC_WIN)
        return g->sounds.winMusic;
    return g->sounds.loseMusic;
}

// play the music for this screen (menu / game loop, win / lose jingle once)
void updateMusic(Game *g)
{
    if (!g->musicOn)
        return;

    int wanted = MUSIC_GAME;
    if (g->state == MENU)
        wanted = MUSIC_MENU;
    else if (g->state == WIN)
        wanted = MUSIC_WIN;
    else if (g->state == LOSE)
        wanted = MUSIC_LOSE;

    if (wanted != g->musicTrack)                // the screen changed: switch tracks
    {
        if (g->musicTrack != MUSIC_NONE)
            StopSound(trackSound(g, g->musicTrack));
        g->musicTrack = MUSIC_NONE;
        if ((wanted == MUSIC_WIN || wanted == MUSIC_LOSE) && g->endTimer < 0.4f)
            return;                             // a short silence before the jingle
        g->musicTrack = wanted;
        PlaySound(trackSound(g, wanted));
    }
    else if (wanted == MUSIC_MENU || wanted == MUSIC_GAME)
    {
        if (!IsSoundPlaying(trackSound(g, wanted)))
            PlaySound(trackSound(g, wanted));   // the track ended: start again (loop)
    }
}

// N: music on / off
void toggleMusic(Game *g)
{
    g->musicOn = !g->musicOn;
    if (!g->musicOn && g->musicTrack != MUSIC_NONE)
    {
        StopSound(trackSound(g, g->musicTrack));
        g->musicTrack = MUSIC_NONE;
    }
}