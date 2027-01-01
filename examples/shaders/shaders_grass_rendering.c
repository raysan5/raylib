/*******************************************************************************************
*
*   raylib [shaders] example - grass rendering
*
*   Example complexity rating: [★★★★] 4/4
*
*   Every blade of grass is one triangle, all of them in the same mesh, so the whole field
*   is a single draw call. Blades grow in tufts to look natural. Press SPACE to compare
*
*   The mesh is generated once on the CPU, the vertex shader adds the wind and lighting
*
*   NOTE: This example requires raylib OpenGL 3.3 or ES2 versions for shaders support,
*         OpenGL 1.1 does not support shaders, recompile raylib to OpenGL 3.3 version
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
#include "raymath.h"
#include "rlgl.h"       // Backface culling

#include <stddef.h>     // Required for: NULL

#if defined(PLATFORM_DESKTOP)
    #define GLSL_VERSION            330
#else   // PLATFORM_ANDROID, PLATFORM_WEB
    #define GLSL_VERSION            100
#endif

#define BLADE_COUNT   30000
#define TUFT_COUNT    500       // Fewer tufts are bigger and easier to see
#define FIELD_RADIUS  6.0f

static Mesh GenMeshGrass(float radius, int bladeCount, int tuftCount, bool useTufts);
static float GetRandomFloat(float min, float max);
static Vector3 GetRandomFieldPosition(float radius);

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const int screenWidth = 800;
    const int screenHeight = 450;

    // Blades are only a few pixels wide, without antialiasing they flicker
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "raylib [shaders] example - grass rendering");

    Camera camera = { 0 };
    camera.position = (Vector3){ 0.0f, 4.2f, 10.2f };
    camera.target = (Vector3){ 0.0f, -0.4f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    // Colors are calculated in the vertex shader, so the default fragment shader is enough
    Shader shader = LoadShader(TextFormat("resources/shaders/glsl%i/grass.vs", GLSL_VERSION), NULL);
    int timeLoc = GetShaderLocation(shader, "time");

    // Roots use the same color as the ground, so blades seem to grow out of it
    const Color groundColor = { 38, 62, 28, 255 };
    Vector4 rootColor = ColorNormalize(groundColor);
    SetShaderValue(shader, GetShaderLocation(shader, "rootColor"), &rootColor, SHADER_UNIFORM_VEC4);

    // NOTE: Reset the RNG to the same seed before each field, so both get the same
    // random sequence and the only difference between them is the tufts
    SetRandomSeed(7);
    Model tuftedGrass = LoadModelFromMesh(GenMeshGrass(FIELD_RADIUS, BLADE_COUNT, TUFT_COUNT, true));

    SetRandomSeed(7);
    Model evenGrass = LoadModelFromMesh(GenMeshGrass(FIELD_RADIUS, BLADE_COUNT, TUFT_COUNT, false));

    tuftedGrass.materials[0].shader = shader;
    evenGrass.materials[0].shader = shader;

    bool useTufts = true;

    SetTargetFPS(60);
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())
    {
        // Update
        //----------------------------------------------------------------------------------
        if (IsKeyPressed(KEY_SPACE)) useTufts = !useTufts;

        // Slow camera orbit
        const float orbitSpeed = 0.1f;
        camera.position = Vector3RotateByAxisAngle(camera.position, camera.up, orbitSpeed*GetFrameTime());

        float time = (float)GetTime();
        SetShaderValue(shader, timeLoc, &time, SHADER_UNIFORM_FLOAT);
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

            ClearBackground(RAYWHITE);
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight, SKYBLUE, RAYWHITE);

            BeginMode3D(camera);

                DrawCylinder((Vector3){ 0.0f, -0.4f, 0.0f }, FIELD_RADIUS, FIELD_RADIUS*0.96f, 0.4f, 64, groundColor);

                // Blades must be visible from both sides, otherwise half of them would be missing
                rlDisableBackfaceCulling();
                DrawModel(useTufts? tuftedGrass : evenGrass, Vector3Zero(), 1.0f, WHITE);
                rlEnableBackfaceCulling();

            EndMode3D();

            DrawText(TextFormat("[SPACE] Tufts: %s", useTufts? "ON" : "OFF"), 10, 10, 10, DARKGRAY);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadModel(tuftedGrass);
    UnloadModel(evenGrass);
    UnloadShader(shader);

    CloseWindow();
    //--------------------------------------------------------------------------------------

    return 0;
}

// Generate a round field of grass, one triangle per blade
static Mesh GenMeshGrass(float radius, int bladeCount, int tuftCount, bool useTufts)
{
    Vector3 *tufts = (Vector3 *)MemAlloc(tuftCount*sizeof(Vector3));
    float *tuftSizes = (float *)MemAlloc(tuftCount*sizeof(float));

    // NOTE: Always generate the tufts, so the same seed gives the same blades with or without them
    for (int i = 0; i < tuftCount; i++)
    {
        tufts[i] = GetRandomFieldPosition(radius);
        tuftSizes[i] = GetRandomFloat(0.0f, 1.0f);
    }

    Mesh mesh = { 0 };
    mesh.triangleCount = bladeCount;
    mesh.vertexCount = bladeCount*3;
    mesh.vertices = (float *)MemAlloc(mesh.vertexCount*3*sizeof(float));
    mesh.normals = (float *)MemAlloc(mesh.vertexCount*3*sizeof(float));
    mesh.texcoords = (float *)MemAlloc(mesh.vertexCount*2*sizeof(float));
    mesh.colors = (unsigned char *)MemAlloc(mesh.vertexCount*4*sizeof(unsigned char));

    for (int i = 0; i < bladeCount; i++)
    {
        Vector3 root = GetRandomFieldPosition(radius);
        float angle = GetRandomFloat(0.0f, 2.0f*PI);
        float height = GetRandomFloat(0.25f, 0.50f);
        float shade = GetRandomFloat(0.0f, 1.0f);
        Vector3 lean = { GetRandomFloat(-0.1f, 0.1f), 0.0f, GetRandomFloat(-0.1f, 0.1f) };

        // Point normals up like the ground, blades face random directions
        // and using their real normals would make the light look noisy
        Vector3 normal = { 0.0f, 1.0f, 0.0f };

        if (useTufts && (tuftCount > 0))
        {
            // Every blade joins its closest tuft which leaves no gaps between tufts
            int closest = 0;
            for (int j = 1; j < tuftCount; j++)
            {
                if (Vector3DistanceSqr(root, tufts[j]) < Vector3DistanceSqr(root, tufts[closest])) closest = j;
            }

            // Blades in a tuft share a similar height and color to look like one plant,
            // when every blade is random the field looks like a carpet
            height *= 0.6f + 0.8f*tuftSizes[closest];
            shade = 0.3f*shade + 0.7f*tuftSizes[closest];

            // Lean away from the middle of the tuft, further out blades lean more
            Vector3 outward = Vector3Subtract(root, tufts[closest]);
            lean = Vector3Add(lean, Vector3Scale(outward, 0.7f));

            // Normals also point outward, so light sees the tuft as one round shape
            normal = Vector3Normalize(Vector3Add(normal, Vector3Scale(outward, 2.5f)));
        }

        // A blade is one triangle, wide at the root and pointed at the tip,
        // the random angle turns it so blades do not all face the same way
        Vector3 side = { 0.03f*cosf(angle), 0.0f, 0.03f*sinf(angle) };
        Vector3 tip = Vector3Add(root, lean);
        tip.y = height;

        Vector3 points[3] = { Vector3Subtract(root, side), Vector3Add(root, side), tip };
        Color color = ColorLerp((Color){ 74, 124, 40, 255 }, (Color){ 176, 204, 84, 255 }, shade);

        for (int j = 0; j < 3; j++)
        {
            int v = 3*i + j;

            mesh.vertices[3*v] = points[j].x;
            mesh.vertices[3*v + 1] = points[j].y;
            mesh.vertices[3*v + 2] = points[j].z;
            mesh.normals[3*v] = normal.x;
            mesh.normals[3*v + 1] = normal.y;
            mesh.normals[3*v + 2] = normal.z;
            mesh.colors[4*v] = color.r;
            mesh.colors[4*v + 1] = color.g;
            mesh.colors[4*v + 2] = color.b;
            mesh.colors[4*v + 3] = color.a;

            // Texcoords are not used for a texture, they tell the shader
            // which vertices are roots (0) and which are tips (1)
            mesh.texcoords[2*v] = 0.0f;
            mesh.texcoords[2*v + 1] = (j == 2)? 1.0f : 0.0f;
        }
    }

    UploadMesh(&mesh, false);

    MemFree(tufts);
    MemFree(tuftSizes);

    return mesh;
}

// GetRandomValue() only returns integers
static float GetRandomFloat(float min, float max)
{
    return Lerp(min, max, (float)GetRandomValue(0, 10000)/10000.0f);
}

// Get a random position on the round field
static Vector3 GetRandomFieldPosition(float radius)
{
    // There is more space further from the middle, without
    // the square root blades would crowd together in the center
    float distance = radius*sqrtf(GetRandomFloat(0.0f, 1.0f));
    float angle = GetRandomFloat(0.0f, 2.0f*PI);

    return (Vector3){ distance*cosf(angle), 0.0f, distance*sinf(angle) };
}
