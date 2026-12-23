/*******************************************************************************************
*
*   raylib [textures] example - blend modes
*
*   Example complexity rating: [★☆☆☆] 1/4
*
*   Example originally created with raylib 3.5, last time updated with raylib 6.5
*
*   Example contributed by Karlo Licudine (@accidentalrebel) and reviewed by Ramon Santamaria (@raysan5)
*   Example redesigned by Jeremy Montgomery (@Sir-Irk)
*
*   Example licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software
*
*   Copyright (c) 2020-2025 Karlo Licudine (@accidentalrebel)
*
********************************************************************************************/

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

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "raylib [textures] example - blend modes");

    const BlendMode modes[6] = {
        BLEND_ALPHA, BLEND_ADDITIVE, BLEND_MULTIPLIED,
        BLEND_ALPHA_PREMULTIPLY, BLEND_ADD_COLORS, BLEND_SUBTRACT_COLORS
    };
    const char *names[6] = {
        "BLEND_ALPHA", "BLEND_ADDITIVE", "BLEND_MULTIPLIED",
        "BLEND_ALPHA_PREMULTIPLY", "BLEND_ADD_COLORS", "BLEND_SUBTRACT_COLORS"
    };

    const Color blue = { 32, 146, 224, 255 };
    const Color red = { 242, 55, 88, 255 };
    const Color yellow = { 251, 177, 24, 255 };
    float alpha = 0.5f;

    SetTargetFPS(60);               // Set our game to run at 60 frames-per-second
    //---------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        // Update
        //----------------------------------------------------------------------------------
        if (GetMouseDelta().x != 0.0f) alpha = (float)GetMouseX()/(screenWidth - 1);
        if (alpha < 0.0f) alpha = 0.0f;
        if (alpha > 1.0f) alpha = 1.0f;
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

            ClearBackground((Color){ 55, 60, 76, 255 });

            for (int i = 0; i < 6; i++)
            {
                int x = (2*(i%3) + 1)*screenWidth/6;
                int y = (i/3)*205 + 90;

                Color left = Fade(red, alpha);
                Color right = Fade(yellow, alpha);

                // Premultiplied alpha scales RGB by alpha as well
                if (modes[i] == BLEND_ALPHA_PREMULTIPLY)
                {
                    left = ColorLerp(BLANK, red, alpha);
                    right = ColorLerp(BLANK, yellow, alpha);
                }

                // Draw the same destination first, then blend the lower circles in order
                DrawCircle(x, y - 26, 56, blue);

                BeginBlendMode(modes[i]);
                    DrawCircle(x - 30, y + 26, 56, left);
                    DrawCircle(x + 30, y + 26, 56, right);
                EndBlendMode();

                DrawText(names[i], x - MeasureText(names[i], 10)/2, y + 90, 10, RAYWHITE);
            }

            DrawText("Move mouse horizontally to adjust alpha of lower circles", 20, 425, 10, LIGHTGRAY);
            DrawText(TextFormat("Alpha: %.2f", alpha), 710, 425, 10, RAYWHITE);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }::

    // De-Initialization
    //--------------------------------------------------------------------------------------
    CloseWindow();            // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}
