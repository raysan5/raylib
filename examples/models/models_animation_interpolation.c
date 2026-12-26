/*******************************************************************************************
*
*   raylib [models] example - animation interpolation
*
*   Example complexity rating: [★★☆☆] 2/4
*
*   Compare the three glTF animation interpolation modes: STEP, LINEAR and CUBICSPLINE
*   All the animations use the same 5 keys, placed on a circle, one every 0.5 seconds
*
*   NOTE: CUBICSPLINE keys also store tangents, the direction and speed of the curve at the key,
*   here they are chosen to follow the circle. If the path leaves the circle, tangents are not
*   being applied correctly, so this example can also be used to check animations loading
*
*   Example originally created with raylib 6.5-dev, last time updated with raylib 6.5-dev
*
*   Example contributed by Jeremy Montgomery (@Sir-Irk)
*
*   Example licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software
*
*   Copyright (c) 2026 Jeremy Montgomery (@Sir-Irk) and Ramon Santamaria (@raysan5)
*
********************************************************************************************/

#include "raylib.h"

#include <math.h>           // Required for: sqrtf(), fabsf()

#define MAX_TRACKS      3   // One track per interpolation mode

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
    InitWindow(screenWidth, screenHeight, "raylib [models] example - animation interpolation");

    // Define the camera to look into our 3d world
    Camera camera = { 0 };
    camera.position = (Vector3){ 0.0f, 12.0f, 8.0f };   // Camera position
    camera.target = (Vector3){ 0.0f, 0.0f, 0.3f };      // Camera looking at point
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };          // Camera up vector (rotation towards target)
    camera.fovy = 9.0f;                                 // Camera near plane height, for orthographic
    camera.projection = CAMERA_ORTHOGRAPHIC;            // Camera projection type

    // Load model and its animations, one per interpolation mode
    Model model = LoadModel("resources/models/gltf/paper_plane.glb");
    int animCount = 0;
    ModelAnimation *anims = LoadModelAnimations("resources/models/gltf/paper_plane.glb", &animCount);
    int trackCount = (animCount < MAX_TRACKS)? animCount : MAX_TRACKS;

    const float radius = 2.0f;                          // Radius of the circle the keys are placed on
    const int keySpacing = 30;                          // Frames between keys, 0.5 seconds
    const Vector3 trackPositions[MAX_TRACKS] = { { -5.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f } };
    const Color trackColors[MAX_TRACKS] = { ORANGE, SKYBLUE, LIME };

    // Get the largest distance between every animation path and the circle
    // NOTE: raylib samples animations at 60 frames per second on loading, keyframePoses contains all the frames
    float maxDistances[MAX_TRACKS] = { 0 };

    for (int i = 0; i < trackCount; i++)
    {
        for (int j = 0; j < anims[i].keyframeCount; j++)
        {
            Vector3 point = anims[i].keyframePoses[j][0].translation;
            float distance = fabsf(sqrtf(point.x*point.x + point.z*point.z) - radius);

            if (distance > maxDistances[i]) maxDistances[i] = distance;
        }
    }

    // Last frame is the same as the first one, it is skipped to get a smooth loop
    int frameCount = (trackCount > 0)? anims[0].keyframeCount - 1 : 1;
    int frame = 0;
    bool paused = false;

    SetTargetFPS(60);                   // Set our game to run at 60 frames-per-second
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())        // Detect window close button or ESC key
    {
        // Update
        //----------------------------------------------------------------------------------
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;

        if (!paused) frame = (frame + 1)%frameCount;
        else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) frame = (frame + 1)%frameCount;
        else if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) frame = (frame + frameCount - 1)%frameCount;
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

            ClearBackground(RAYWHITE);

            BeginMode3D(camera);

                for (int i = 0; i < trackCount; i++)
                {
                    // Draw the circle and the animation path, one dot per frame, bigger on the keys
                    DrawCircle3D(trackPositions[i], radius, (Vector3){ 1.0f, 0.0f, 0.0f }, 90.0f, GRAY);

                    for (int j = 0; j < frameCount; j++)
                    {
                        Vector3 point = anims[i].keyframePoses[j][0].translation;
                        point.x += trackPositions[i].x;

                        if (j%keySpacing == 0) DrawCube(point, 0.18f, 0.18f, 0.18f, DARKGRAY);
                        else DrawCube(point, 0.06f, 0.06f, 0.06f, trackColors[i]);
                    }

                    // Same model is used for all the tracks, so its pose must be updated before every draw
                    UpdateModelAnimation(model, anims[i], (float)frame);
                    DrawModel(model, trackPositions[i], 1.0f, trackColors[i]);
                }

            EndMode3D();

            for (int i = 0; i < trackCount; i++)
            {
                Vector3 labelPosition = { trackPositions[i].x, 0.0f, radius + 1.0f };
                Vector2 label = GetWorldToScreen(labelPosition, camera);
                const char *distanceText = TextFormat("Max distance to circle: %.2f", maxDistances[i]);

                DrawText(anims[i].name, (int)label.x - MeasureText(anims[i].name, 20)/2, (int)label.y, 20, DARKGRAY);
                DrawText(distanceText, (int)label.x - MeasureText(distanceText, 10)/2, (int)label.y + 24, 10, GRAY);
            }

            DrawText("Same keys, different interpolation", 10, 10, 20, DARKGRAY);
            DrawText("SPACE: Pause | LEFT/RIGHT: Previous/Next frame when paused", 10, 36, 10, GRAY);
            DrawText(TextFormat("Frame: %03i/%03i", frame, frameCount), 10, screenHeight - 20, 10, GRAY);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadModelAnimations(anims, animCount);    // Unload model animations data
    UnloadModel(model);         // Unload model

    CloseWindow();              // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}
