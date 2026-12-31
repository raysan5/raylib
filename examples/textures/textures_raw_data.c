/*******************************************************************************************
*
*   raylib [textures] example - raw data
*
*   Example complexity rating: [★★★☆] 3/4
*
*   NOTE: Images are loaded in CPU memory (RAM); textures are loaded in GPU memory (VRAM)
*
*   Example originally created with raylib 1.3, last time updated with raylib 3.5
*
*   Example licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software
*
*   Copyright (c) 2015-2025 Ramon Santamaria (@raysan5)
*
********************************************************************************************/

#include "raylib.h"

#include <string.h>

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "raylib [textures] example - raw data");
    
    // Load raw image data (384x512, 32bit RGBA, no file header)
    //----------------------------------------------------------------------------------
#define USE_RAYLIB_LOADIMAGERAW
#if defined(USE_RAYLIB_LOADIMAGERAW)
    Image image = LoadImageRaw("resources/fudesumi.raw", 384, 512, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 0);
    Texture2D texture = LoadTextureFromImage(image); // Upload CPU (RAM) image to GPU (VRAM)
    UnloadImage(image); // Unload CPU (RAM) image data
#else
    // NOTE: LoadImageRaw() is not flexible enough and some users could need more
    // control when loading raw image data from a file, for example .exe files containing 
    // appended data, for that reason, below code is provide for reference
    
    // 1. Load image file data
    int dataSize = 0;
    unsigned char *fileData = LoadFileData("resources/fudesumi.raw", &dataSize);
    
    // 2. Define image properties
    // NOTE: For raw images, user must know them
    Image image = { 0 };
    image.width = 384;
    image.height = 512;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    image.mipmaps = 1;
    
    // 3. Get image data size and potential file offset
    int headerSize = 0; // Offset to image data
    int imageDataSize = GetPixelDataSize(image.width, image.height, image.format);
    
    // Seecurity check to avoid reading beyond bounds
    if ((dataSize >= (imageDataSize + headerSize))
    {
        // 4. Allocate memory for image data and copy from file
        // NOTE: Using MemAlloc() to make sure the same internal allocator
        // is used to match UnloadImage() internal free()
        image.data = MemAlloc(imageDataSize); 
        memcpy(image.data, fileData + headerSize, imageDataSize);
    }
    else image = (Image){ 0 }; // Clear image properties
    
    // 5. Free file data
    UnloadFileData(fileData);

    // 6. Upload image data from RAM (CPU-side) to VRAM (GPU-side) 
    Texture2D texture = LoadTextureFromImage(image);
    
    // 7. Unload image data from RAM (CPU-side)
    UnloadImage(image);
#endif
    //----------------------------------------------------------------------------------

    // Generate a checked texture by code
    int imWidth = 960;
    int imHeight = 480;

    // Dynamic memory allocation to store pixels data (Color type)
    // WARNING: Using raylib provided MemAlloc() that uses default raylib
    // internal memory allocator, so this data can be freed using UnloadImage()
    // that also uses raylib internal memory de-allocator
    Color *pixels = (Color *)MemAlloc(imWidth*imHeight*sizeof(Color));

    for (int y = 0; y < imHeight; y++)
    {
        for (int x = 0; x < imWidth; x++)
        {
            if (((x/32+y/32)/1)%2 == 0) pixels[y*imWidth + x] = ORANGE;
            else pixels[y*imWidth + x] = GOLD;
        }
    }

    // Load pixels data into an image structure and create texture
    // NOTE: We can assign pixels directly to data because Color is R8G8B8A8
    // data structure defining that pixelformat, format must be set properly
    Image imChecked = {
        .data = pixels,
        .width = imWidth,
        .height = imHeight,
        .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
        .mipmaps = 1
    };

    Texture2D texChecked = LoadTextureFromImage(imChecked);
    UnloadImage(imChecked);         // Unload CPU (RAM) image data (pixels)

    SetTargetFPS(60);               // Set our game to run at 60 frames-per-second
    //---------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        // Update
        //----------------------------------------------------------------------------------
        // TODO: Update your variables here
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

            ClearBackground(RAYWHITE);

            DrawTexture(texChecked, screenWidth/2 - texChecked.width/2, screenHeight/2 - texChecked.height/2, Fade(WHITE, 0.5f));
            DrawTexture(texture, 430, -30, WHITE);

            DrawText("CHECKED TEXTURE ", 84, 85, 30, BROWN);
            DrawText("GENERATED by CODE", 72, 148, 30, BROWN);
            DrawText("and RAW IMAGE LOADING", 46, 210, 30, BROWN);

            DrawText("(c) Fudesumi sprite by Eiden Marsal", 310, screenHeight - 20, 10, BROWN);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadTexture(texture);    // Texture unloading
    UnloadTexture(texChecked);     // Texture unloading

    CloseWindow();              // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}