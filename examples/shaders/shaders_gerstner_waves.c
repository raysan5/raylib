/*******************************************************************************************
*
*   raylib [shaders] example - Gerstner waves
*
*   Example complexity rating: [★★★★] 4/4
*
*   Update a plane's positions and normals on the CPU. Press SPACE to compare
*   Gerstner waves with the same waves moving only up and down.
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
#include "rlgl.h"       // Default mesh buffer indices

#if defined(PLATFORM_DESKTOP)
    #define GLSL_VERSION            330
#else   // PLATFORM_ANDROID, PLATFORM_WEB
    #define GLSL_VERSION            100
#endif

#define PLANE_WIDTH   44.0f
#define PLANE_LENGTH  32.0f

typedef struct GerstnerWave {
    Vector2 direction;  // Travel direction on the XZ plane
    float k;            // Wave number (radians per meter)
    float speed;        // Crest speed (meters per second)
    float amplitude;    // Height above the resting surface (meters)
} GerstnerWave;

static GerstnerWave CreateWave(Vector2 direction, float wavelength, float steepness);
static void UpdateWaves(Mesh mesh, const GerstnerWave *waves, int waveCount, float time, bool horizontal);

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
    InitWindow(screenWidth, screenHeight, "raylib [shaders] example - Gerstner waves");

    Camera camera = { 0 };
    camera.position = (Vector3){ 0.0f, 2.7f, 10.0f };
    camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    Shader shader = LoadShader(TextFormat("resources/shaders/glsl%i/lighting.vs", GLSL_VERSION),
                               TextFormat("resources/shaders/glsl%i/gerstner.fs", GLSL_VERSION));
    SetShaderValue(shader, GetShaderLocation(shader, "viewPos"), &camera.position, SHADER_UNIFORM_VEC3);

    Model water = LoadModelFromMesh(GenMeshPlane(PLANE_WIDTH, PLANE_LENGTH, 256, 192));
    water.materials[0].shader = shader;

    // Keep the sum of steepness values below 1 to avoid folding the surface
    const GerstnerWave waves[] = {
        CreateWave((Vector2){  0.8f, 0.6f }, 6.0f, 0.54f),
        CreateWave((Vector2){ -0.6f, 0.8f }, 4.1f, 0.20f),
        CreateWave((Vector2){  0.0f, 1.0f }, 2.1f, 0.13f),
        CreateWave((Vector2){  1.0f, 0.0f }, 1.1f, 0.10f)
    };
    const int waveCount = sizeof(waves)/sizeof(waves[0]);

    bool horizontal = true;

    SetTargetFPS(60);
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())
    {
        // Update
        //----------------------------------------------------------------------------------
        if (IsKeyPressed(KEY_SPACE)) horizontal = !horizontal;

        UpdateWaves(water.meshes[0], waves, waveCount, (float)GetTime(), horizontal);
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

            ClearBackground(RAYWHITE);
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight/3, SKYBLUE, RAYWHITE);

            BeginMode3D(camera);
                DrawModel(water, Vector3Zero(), 1.0f, WHITE);
            EndMode3D();

            DrawText(TextFormat("[SPACE] Horizontal motion: %s", horizontal? "ON" : "OFF"), 10, 10, 10, DARKGRAY);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadModel(water);
    UnloadShader(shader);

    CloseWindow();
    //--------------------------------------------------------------------------------------

    return 0;
}

// For deep water, longer waves travel faster. Steepness is amplitude times k.
static GerstnerWave CreateWave(Vector2 direction, float wavelength, float steepness)
{
    float k = 2.0f*PI/wavelength;
    return (GerstnerWave){ Vector2Normalize(direction), k, sqrtf(9.81f/k), steepness/k };
}

// Displace the plane and update the normals used for lighting
static void UpdateWaves(Mesh mesh, const GerstnerWave *waves, int waveCount, float time, bool horizontal)
{
    for (int i = 0; i < mesh.vertexCount; i++)
    {
        // Recover the original flat position from the unchanged texture coordinates
        float x = (mesh.texcoords[2*i] - 0.5f)*PLANE_WIDTH;
        float z = (mesh.texcoords[2*i + 1] - 0.5f)*PLANE_LENGTH;

        Vector3 position = { x, 0.0f, z };
        Vector3 tangentX = { 1.0f, 0.0f, 0.0f };
        Vector3 tangentZ = { 0.0f, 0.0f, 1.0f };

        for (int j = 0; j < waveCount; j++)
        {
            GerstnerWave wave = waves[j];
            Vector2 dir = wave.direction;
            float phase = wave.k*(dir.x*x + dir.y*z - wave.speed*time);
            float sine = wave.amplitude*sinf(phase);
            float cosine = wave.amplitude*cosf(phase);

            // Move vertices towards the crest, making it sharper and the trough wider
            float offset = horizontal? cosine : 0.0f;
            position.x += dir.x*offset;
            position.y += sine;
            position.z += dir.y*offset;

            // Differentiate with respect to phase, then apply the chain rule for X and Z
            float offsetSlope = horizontal? -sine : 0.0f;
            Vector3 derivative = { dir.x*offsetSlope, cosine, dir.y*offsetSlope };
            tangentX = Vector3Add(tangentX, Vector3Scale(derivative, wave.k*dir.x));
            tangentZ = Vector3Add(tangentZ, Vector3Scale(derivative, wave.k*dir.y));
        }

        Vector3 normal = Vector3Normalize(Vector3CrossProduct(tangentZ, tangentX));

        mesh.vertices[3*i] = position.x;
        mesh.vertices[3*i + 1] = position.y;
        mesh.vertices[3*i + 2] = position.z;
        mesh.normals[3*i] = normal.x;
        mesh.normals[3*i + 1] = normal.y;
        mesh.normals[3*i + 2] = normal.z;
    }

    // Only the positions and normals change each frame
    UpdateMeshBuffer(mesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION, mesh.vertices, mesh.vertexCount*3*sizeof(float), 0);
    UpdateMeshBuffer(mesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL, mesh.normals, mesh.vertexCount*3*sizeof(float), 0);
}
