// assets.c — assets: sound effects made in code, loading and freeing images
// AI disclosure: written with help from AI tools (Claude / Claude Code); see README.md.

#include <stdlib.h>
#include <math.h>     // powf, fabsf
#include "game.h"

// ================= Sound effects =================

// "calculate" a sound effect in code: the frequency slides from startFreq to endFreq over duration
//   seconds
//   frequency = vibrations per second; higher = higher pitch
static Sound makeSound(float startFreq, float endFreq, float duration)
{
    int sampleRate = 44100;                      // 44100 samples per second (CD quality)
    int count = (int)(sampleRate * duration);    // total number of samples
    short *samples = malloc(count * sizeof(short));

    float phase = 0;                             // position inside one vibration (0 ~ 1)
    for (int i = 0; i < count; i++)
    {
        float progress = (float)i / count;       // progress 0 → 1
        float freq = startFreq + (endFreq - startFreq) * progress;
        phase += freq / sampleRate;
        if (phase >= 1)
            phase -= 1;

        float volume = 0.3f * (1 - progress);    // quieter towards the end (fade out)

        // square wave: push up for the first half of each vibration, pull down for the second
        //   half, sounds like a retro console
        if (phase < 0.5f)
            samples[i] = (short)(volume * 32767);
        else
            samples[i] = (short)(-volume * 32767);
    }

    Wave wave = { count, sampleRate, 16, 1, samples };  // samples, sample rate, 16-bit, mono, data
    Sound sound = LoadSoundFromWave(wave);              // Raylib makes its own copy
    free(samples);                                      // so our copy can be freed
    return sound;
}

// frequency of a note. semitone = semitones away from A (440 Hz); 12 semitones higher (one octave)
//   doubles the frequency
static float noteFreq(int semitone)
{
    return 440.0f * powf(2.0f, semitone / 12.0f);
}

// "compose" a looping piece in code: 4 bars of 16 steps, one chord per bar
//   the lead plays a fast arpeggio of the chord, a bass line plays the root below it
//   roots: root of each chord (semitones from A), thirds: 3 = minor chord, 4 = major chord
//   stepTime: seconds per step (smaller = faster), octaveJump: 1 = second half of each beat
//   one octave higher
static Sound makeLoop(const int roots[4], const int thirds[4], float stepTime,
                      float leadVolumeMax, float bassVolume, int octaveJump)
{
    int sampleRate = 44100;
    int steps = 64;                             // 4 bars × 16 steps
    int stepSamples = (int)(sampleRate * stepTime);
    int count = steps * stepSamples;
    short *samples = malloc(count * sizeof(short));
    int arp[4] = { 0, 1, 2, 1 };                // arpeggio order: root, third, fifth, third

    float leadPhase = 0, bassPhase = 0;
    for (int step = 0; step < steps; step++)
    {
        int bar = step / 16;                    // which bar
        int root = roots[bar];
        int notes[3] = { root, root + thirds[bar], root + 7 };   // the three notes of the chord

        float lead = noteFreq(notes[arp[step % 4]]);
        if (octaveJump && step % 8 >= 4)
            lead *= 2;                          // one octave higher, for more variety
        float bass = noteFreq(root - 24);       // bass: two octaves lower

        for (int i = 0; i < stepSamples; i++)
        {
            float t = (float)i / stepSamples;   // progress through this note (0 → 1)

            leadPhase += lead / sampleRate;
            if (leadPhase >= 1)
                leadPhase -= 1;
            bassPhase += bass / sampleRate;
            if (bassPhase >= 1)
                bassPhase -= 1;

            // lead: narrow square wave (up only 25% of the time), each note fades quickly
            float leadWave = -1;
            if (leadPhase < 0.25f)
                leadWave = 1;
            float leadVolume = leadVolumeMax * (1 - t);

            // bass: triangle wave, rounder and fuller
            float bassWave = 4 * fabsf(bassPhase - 0.5f) - 1;

            float value = leadWave * leadVolume + bassWave * bassVolume;
            samples[step * stepSamples + i] = (short)(value * 32767);
        }
    }

    Wave wave = { count, sampleRate, 16, 1, samples };
    Sound music = LoadSoundFromWave(wave);
    free(samples);
    return music;
}

// "compose" a short jingle that plays once: a list of notes, each with its own length
//   every note is a square wave plus the same note one octave lower, for a fuller sound
static Sound makeJingle(const int notes[], const float lengths[], int noteCount)
{
    int sampleRate = 44100;
    int count = 0;
    for (int n = 0; n < noteCount; n++)
        count += (int)(sampleRate * lengths[n]);
    short *samples = malloc(count * sizeof(short));

    int index = 0;
    float phase = 0;
    for (int n = 0; n < noteCount; n++)
    {
        float freq = noteFreq(notes[n]);
        int noteSamples = (int)(sampleRate * lengths[n]);
        for (int i = 0; i < noteSamples; i++)
        {
            float t = (float)i / noteSamples;   // progress through this note (0 → 1)
            phase += freq / sampleRate;
            if (phase >= 2)
                phase -= 2;                     // 0 ~ 2: two vibrations of the high note

            float high = -1;                    // the note itself
            if (phase - (int)phase < 0.5f)
                high = 1;
            float low = -1;                     // one octave lower = half as fast
            if (phase < 1)
                low = 1;

            // short notes fade a little, the last note fades out completely
            float volume = 0.15f * (1 - 0.5f * t);
            if (n == noteCount - 1)
                volume = 0.15f * (1 - t);

            samples[index++] = (short)((high + 0.5f * low) * volume * 32767);
        }
    }

    Wave wave = { count, sampleRate, 16, 1, samples };
    Sound jingle = LoadSoundFromWave(wave);
    free(samples);
    return jingle;
}

// create all sound effects at once
void loadSounds(Sounds *s)
{
    s->eat     = makeSound(600, 900, 0.08f);   // short rising "beep"
    s->booster = makeSound(400, 1200, 0.25f);  // slide up
    s->crash   = makeSound(300, 60, 0.4f);     // drop down
    s->levelUp = makeSound(500, 1000, 0.35f);
    s->golden  = makeSound(800, 1600, 0.2f);   // golden apple: higher and brighter

    // menu: slow and calm, Am → Em → F → G, softer lead, no octave jumps
    int menuRoots[4] = { 0, -5, -4, -2 };
    int menuThirds[4] = { 3, 3, 4, 4 };
    s->menuMusic = makeLoop(menuRoots, menuThirds, 0.2f, 0.07f, 0.14f, 0);

    // game: fast and energetic, Am → F → C → G
    int gameRoots[4] = { 0, -4, 3, -2 };
    int gameThirds[4] = { 3, 4, 4, 4 };
    s->gameMusic = makeLoop(gameRoots, gameThirds, 0.125f, 0.12f, 0.18f, 1);

    // win: a rising fanfare C → E → G → high C (held)
    int winNotes[4] = { 3, 7, 10, 15 };
    float winLengths[4] = { 0.12f, 0.12f, 0.12f, 0.8f };
    s->winMusic = makeJingle(winNotes, winLengths, 4);

    // game over: a slow falling line A → F → D → low A (held)
    int loseNotes[4] = { 0, -4, -7, -12 };
    float loseLengths[4] = { 0.25f, 0.25f, 0.25f, 0.9f };
    s->loseMusic = makeJingle(loseNotes, loseLengths, 4);

    SetSoundVolume(s->menuMusic, MUSIC_VOLUME);
    SetSoundVolume(s->gameMusic, MUSIC_VOLUME);
    SetSoundVolume(s->winMusic, MUSIC_VOLUME);
    SetSoundVolume(s->loseMusic, MUSIC_VOLUME);
}

// free all sound effects
void unloadSounds(Sounds *s)
{
    UnloadSound(s->eat);
    UnloadSound(s->booster);
    UnloadSound(s->crash);
    UnloadSound(s->levelUp);
    UnloadSound(s->golden);
    UnloadSound(s->menuMusic);
    UnloadSound(s->gameMusic);
    UnloadSound(s->winMusic);
    UnloadSound(s->loseMusic);
}

// ================= Images =================

// load one image; a missing file is fine, a colored block is drawn instead
static Texture2D loadImage(const char *path)
{
    Texture2D texture = { 0 };
    if (FileExists(path))
    {
        texture = LoadTexture(path);
        if (texture.width > 64)
        {
            // large images (e.g. 512x512) are shrunk a lot: build smaller versions (mipmaps) first
            //   to avoid jagged edges
            GenTextureMipmaps(&texture);
            SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
        }
        else
        {
            // keep small pixel art sharp when enlarged
            SetTextureFilter(texture, TEXTURE_FILTER_POINT);
        }
        // don't "repeat" the image edges: otherwise the left edge picks up pixels from the right
        //   and a thin line appears
        SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
    }
    return texture;
}

// load all images (all in the assets folder)
void loadTextures(Textures *t)
{
    t->head     = loadImage("assets/head.png");
    t->body     = loadImage("assets/body.png");
    t->corner   = loadImage("assets/corner.png");
    t->tail     = loadImage("assets/tail.png");
    t->apple    = loadImage("assets/apple.png");
    t->booster  = loadImage("assets/booster.png");
    t->obstacle = loadImage("assets/obstacle.png");
    t->floor    = loadImage("assets/floor.png");
    t->cover    = loadImage("assets/cover.png");

    // font: load it big (64) so it stays sharp when drawn at any size
    if (FileExists(FONT_FILE))
    {
        t->font = LoadFontEx(FONT_FILE, 64, NULL, 0);
        SetTextureFilter(t->font.texture, TEXTURE_FILTER_BILINEAR);
        t->hasFont = 1;
    }
    else
    {
        t->font = GetFontDefault();             // no font file: use Raylib's built-in font
        t->hasFont = 0;
    }
}

// free all images (id 0 = not loaded, nothing to free)
void unloadTextures(Textures *t)
{
    if (t->head.id > 0)     UnloadTexture(t->head);
    if (t->body.id > 0)     UnloadTexture(t->body);
    if (t->corner.id > 0)   UnloadTexture(t->corner);
    if (t->tail.id > 0)     UnloadTexture(t->tail);
    if (t->apple.id > 0)    UnloadTexture(t->apple);
    if (t->booster.id > 0)  UnloadTexture(t->booster);
    if (t->obstacle.id > 0) UnloadTexture(t->obstacle);
    if (t->floor.id > 0)    UnloadTexture(t->floor);
    if (t->cover.id > 0)    UnloadTexture(t->cover);
    if (t->hasFont)         UnloadFont(t->font);   // the default font belongs to Raylib
}
