/*******************************************************************************************
*
*   raylib [core] example - programmatic window resize
*
*   This example checks that IsWindowResized() also reports resizes made through
*   SetWindowSize(), not only resizes made by the user with the mouse. Every time
*   SPACE is pressed the window is resized and the status bar turns red for one
*   frame when the resize is detected.
*
*   Example complexity rating: [★☆☆☆] 1/4
*
*   Example licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software
*
**********************************************************************************************/

#include "raylib.h"

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const int screenWidth = 800;
    const int screenHeight = 450;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(screenWidth, screenHeight, "raylib [core] example - programmatic resize");

    int newWidth = screenWidth;
    int newHeight = screenHeight;

    SetTargetFPS(60);
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())
    {
        // Update
        //----------------------------------------------------------------------------------
        if (IsKeyPressed(KEY_SPACE))
        {
            newWidth = (newWidth == screenWidth)? 640 : screenWidth;
            newHeight = (newHeight == screenHeight)? 360 : screenHeight;
            SetWindowSize(newWidth, newHeight);
        }
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

            ClearBackground(RAYWHITE);

            DrawText("Press SPACE to resize the window", 190, 180, 20, DARKGRAY);

            // This must also be true for resizes triggered by SetWindowSize()
            if (IsWindowResized()) DrawText("WINDOW RESIZED!", 190, 220, 20, RED);
            else DrawText("Window size unchanged", 190, 220, 20, LIGHTGRAY);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    CloseWindow();
    //--------------------------------------------------------------------------------------

    return 0;
}
