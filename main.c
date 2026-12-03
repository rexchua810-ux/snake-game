#include <stdlib.h>     // srand
#include <time.h>       // time
#include "game.h"

int main(void)
{
    srand(time(NULL));                  // different random items every game

    // ==================== Set up ====================

    Game game = {0};                    // all game data, passed by pointer (no global variables)
    initGame(&game);

    openWindow();
    RenderTexture2D canvas = LoadRenderTexture(SCREEN_W, SCREEN_H);    // 600x660 canvas
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_BILINEAR);         // smoother when scaled

    InitAudioDevice();                  // open the audio device
    loadSounds(&game.sounds);           // create the sound effects
    loadTextures(&game.textures);       // load the images and the font

    // ==================== Game loop ====================

    int quit = 0;
    while (!WindowShouldClose() && !quit)
    {
        quit = updateGame(&game);       // keys and game rules
        drawGame(&game, canvas);        // draw this frame
    }

    // ==================== Clean up ====================

    unloadTextures(&game.textures);     // free the images
    unloadSounds(&game.sounds);         // free the sound effects
    CloseAudioDevice();                 // close the audio device
    UnloadRenderTexture(canvas);        // free the canvas
    CloseWindow();
    freeGame(&game);                    // free the map and the snake (malloc)
    return 0;
}