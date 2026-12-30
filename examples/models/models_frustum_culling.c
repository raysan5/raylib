/*******************************************************************************************
*
*   raylib [models] example - frustum culling
*
*   Example complexity rating: [★★★☆] 3/4
*
*   Example demonstrates view frustum culling using six clipping planes
*   Tests axis-aligned bounding boxes (AABBs) with perspective and orthographic projections
*
*   Example originally created with raylib 6.2, last time updated with raylib 6.5-dev
*
*   References:
*       LearnOpenGL - Frustum Culling
*       https://learnopengl.com/Guest-Articles/2021/Scene/Frustum-Culling
*
*   Example licensed under the zlib/libpng license
*
*   SPDX-License-Identifier: Zlib
*
*   Copyright (c) 2026 Kojima Ryoichi (@LuisR385)
*
********************************************************************************************/

#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"

#include <stddef.h>
#include <math.h>

//----------------------------------------------------------------------------------
// Defines and Macros
//----------------------------------------------------------------------------------
// Tolerance to avoid precision errors at frustum boundaries
#define FRUSTUM_EPSILON 0.01f
#define GRID_SIZE       50
#define OBJECT_COUNT    (GRID_SIZE*GRID_SIZE)

//----------------------------------------------------------------------------------
// Types and Structures Definition
//----------------------------------------------------------------------------------
typedef enum FrustumSide {
    FRUSTUM_NEAR, FRUSTUM_FAR, FRUSTUM_LEFT, FRUSTUM_RIGHT, FRUSTUM_TOP, FRUSTUM_BOTTOM, FRUSTUM_COUNT
} FrustumSide;

// Plane represented by the equation: dot(normal, point) + distance = 0
typedef struct FrustumPlane {
    Vector3 normal;
    float distance;
} FrustumPlane;

// Camera viewing volume defined by six inward-facing planes
typedef struct Frustum {
    FrustumPlane planes[FRUSTUM_COUNT];
    Vector3 corners[8];
} Frustum;

//----------------------------------------------------------------------------------
// Module Functions Declaration
//----------------------------------------------------------------------------------
static FrustumPlane CreateFrustumPlane(Vector3 point, Vector3 normal);
static bool UpdateFrustum(Frustum *frustum, Camera3D camera, float aspect, float nearClip, float farClip);
static bool CheckCollisionFrustumBox(const Frustum *frustum, BoundingBox bounds);
static void DrawFrustum(const Frustum *frustum, Color color);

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
    InitWindow(screenWidth, screenHeight, "raylib [models] example - frustum culling");
    SetWindowMinSize(screenWidth, screenHeight);
    rlSetClipPlanes(0.1f, 100.0f);

    Camera3D camera = { { 0, 8, 15 }, { 0, 0, 0 }, { 0, 1, 0 }, 60.0f, CAMERA_PERSPECTIVE };

    // Precompute the unit cubes and their world-space bounding boxes
    static Vector3 positions[OBJECT_COUNT] = { 0 };
    static BoundingBox bounds[OBJECT_COUNT] = { 0 };
    Vector3 half = { 0.5f, 0.5f, 0.5f };
    for (int i = 0; i < OBJECT_COUNT; i++)
    {
        int x = i%GRID_SIZE - GRID_SIZE/2;
        int z = i/GRID_SIZE - GRID_SIZE/2;
        positions[i] = (Vector3){ x*3.0f, 0.5f, z*3.0f };
        bounds[i] = (BoundingBox){ Vector3Subtract(positions[i], half), Vector3Add(positions[i], half) };
    }

    Frustum frustum = { 0 };
    bool enableCulling = true;
    bool freezeFrustum = false;
    bool debugBounds = false;
    bool frustumValid = false;
    bool debugFrustum = false;

    DisableCursor();
    SetTargetFPS(60);
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())
    {
        // Update
        //----------------------------------------------------------------------------------
        if (IsKeyPressed(KEY_C)) enableCulling = !enableCulling;
        if (IsKeyPressed(KEY_F)) freezeFrustum = !freezeFrustum;
        if (IsKeyPressed(KEY_B)) debugBounds = !debugBounds;
        if (IsKeyPressed(KEY_V)) debugFrustum = !debugFrustum;

        if (IsKeyPressed(KEY_P))
        {
            bool perspective = (camera.projection == CAMERA_PERSPECTIVE);
            camera.projection = (perspective)? CAMERA_ORTHOGRAPHIC : CAMERA_PERSPECTIVE;
            camera.fovy = (perspective)? 30.0f : 60.0f;
        }

        UpdateCamera(&camera, CAMERA_FREE);

        float step = (camera.projection == CAMERA_PERSPECTIVE)? 45.0f : 20.0f;
        if (IsKeyDown(KEY_UP)) camera.fovy += step*GetFrameTime();
        if (IsKeyDown(KEY_DOWN)) camera.fovy -= step*GetFrameTime();
        camera.fovy = Clamp(camera.fovy, 5.0f, 120.0f);

        // Freeze the planes and corners to inspect them from another viewpoint
        if (!freezeFrustum || !frustumValid)
        {
            float aspect = (GetRenderHeight() > 0)? (float)GetRenderWidth()/GetRenderHeight() : 0.0f;
            frustumValid = UpdateFrustum(&frustum, camera, aspect, rlGetCullDistanceNear(), rlGetCullDistanceFar());
        }

        int culled = 0;
        //----------------------------------------------------------------------------------
        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();
        ClearBackground(WHITE);
        BeginMode3D(camera);
        DrawGrid(GRID_SIZE*3, 1.0f);

        for (int i = 0; i < OBJECT_COUNT; i++)
        {
            bool visible = !frustumValid || CheckCollisionFrustumBox(&frustum, bounds[i]);

            if (enableCulling && !visible)
            {
                culled++;
                if (debugBounds) DrawBoundingBox(bounds[i], RED);
                continue;
            }

            DrawCube(positions[i], 1.0f, 1.0f, 1.0f, (visible)? SKYBLUE : GRAY);
        }

        if (debugFrustum && frustumValid) DrawFrustum(&frustum, RED);

        EndMode3D();

        Color panelColor = { 25, 29, 35, 255 };
        DrawRectangle(10, 10, 218, 128, panelColor);
        DrawText("FRUSTUM CULLING", 20, 20, 20, WHITE);
        DrawText(TextFormat("Submitted  %i / %i", OBJECT_COUNT - culled, OBJECT_COUNT), 20, 48, 18, SKYBLUE);
        DrawText(TextFormat("Culled  %i  (%.1f%%)", culled, 100.0f*culled/OBJECT_COUNT), 20, 71, 18, WHITE);
        DrawText(TextFormat("%s  %.1f", (camera.projection == CAMERA_PERSPECTIVE)? "FOV (deg)" : "Ortho height",
            camera.fovy), 20, 94, 16, LIGHTGRAY);
        DrawText(TextFormat("%i FPS", GetFPS()), 20, 114, 16, GREEN);

        int y = GetScreenHeight() - 26;
        DrawRectangle(0, y - 9, GetScreenWidth(), 35, panelColor);
        DrawText("[C] Culling", 14, y, 16, (enableCulling)? SKYBLUE : WHITE);
        DrawText("[F] Freeze", 128, y, 16, (freezeFrustum)? SKYBLUE : WHITE);
        DrawText("[V] Wireframe", 238, y, 16, (debugFrustum)? SKYBLUE : WHITE);
        DrawText("[B] Bounds", 375, y, 16, (debugBounds)? SKYBLUE : WHITE);
        DrawText("[P] Projection", 490, y, 16, WHITE);
        DrawText("[UP/DOWN] FOV/Size", 618, y, 16, WHITE);
        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    CloseWindow();
    //--------------------------------------------------------------------------------------
    return 0;
}

//------------------------------------------------------------------------------------
// Module Functions Definition
//------------------------------------------------------------------------------------

// Create a plane from a point on the plane and its normal
static FrustumPlane CreateFrustumPlane(Vector3 point, Vector3 normal)
{
    normal = Vector3Normalize(normal);
    return (FrustumPlane) { normal, -Vector3DotProduct(normal, point) };
}

// Update frustum planes from camera parameters
static bool UpdateFrustum(Frustum *frustum, Camera3D camera, float aspect, float nearClip, float farClip)
{
    if ((frustum == NULL) || !isfinite(aspect) || !isfinite(nearClip) ||
        !isfinite(farClip) || !isfinite(camera.fovy)) return false;
    if ((aspect <= 0.0f) || (nearClip <= 0.0f) || (farClip <= nearClip) || (camera.fovy <= 0.0f)) return false;
    if ((camera.projection != CAMERA_PERSPECTIVE) && (camera.projection != CAMERA_ORTHOGRAPHIC)) return false;
    if ((camera.projection == CAMERA_PERSPECTIVE) && (camera.fovy >= 180.0f)) return false;

    Vector3 vectors[] = { camera.position, camera.target, camera.up };
    for (int i = 0; i < 3; i++)
        if (!isfinite(vectors[i].x) || !isfinite(vectors[i].y) || !isfinite(vectors[i].z)) return false;

    Vector3 direction = Vector3Subtract(camera.target, camera.position);
    if (Vector3LengthSqr(direction) <= 1.0e-12f) return false;

    Vector3 forward = Vector3Normalize(direction);
    Vector3 right = Vector3CrossProduct(forward, camera.up);
    if (Vector3LengthSqr(right) <= 1.0e-12f) return false;
    right = Vector3Normalize(right);

    Vector3 up = Vector3Normalize(Vector3CrossProduct(right, forward));
    Vector3 pos = camera.position;
    FrustumPlane *p = frustum->planes;

    // NOTE: All plane normals point towards the inside of the frustum
    p[FRUSTUM_NEAR] = CreateFrustumPlane(Vector3Add(pos, Vector3Scale(forward, nearClip)), forward);
    p[FRUSTUM_FAR] = CreateFrustumPlane(Vector3Add(pos, Vector3Scale(forward, farClip)), Vector3Negate(forward));
    bool perspective = (camera.projection == CAMERA_PERSPECTIVE);

    // NOTE: For perspective projection, h is the half-height at unit depth
    // For orthographic projection, h is the actual half-height in world units
    float h = (perspective)? tanf(camera.fovy*DEG2RAD*0.5f) : camera.fovy*0.5f;
    Vector3 horizontal = Vector3Scale(right, h*aspect);
    Vector3 vertical = Vector3Scale(up, h);
    if (perspective)
    {
        // Perspective frustum: Side planes pass through the camera position
        p[FRUSTUM_LEFT] = CreateFrustumPlane(pos, Vector3CrossProduct(Vector3Subtract(forward, horizontal), up));
        p[FRUSTUM_RIGHT] = CreateFrustumPlane(pos, Vector3CrossProduct(up, Vector3Add(forward, horizontal)));
        p[FRUSTUM_TOP] = CreateFrustumPlane(pos, Vector3CrossProduct(Vector3Add(forward, vertical), right));
        p[FRUSTUM_BOTTOM] = CreateFrustumPlane(pos, Vector3CrossProduct(right, Vector3Subtract(forward, vertical)));
    }
    else
    {
        // Orthographic frustum: Opposite side planes are parallel
        p[FRUSTUM_LEFT] = CreateFrustumPlane(Vector3Subtract(pos, horizontal), right);
        p[FRUSTUM_RIGHT] = CreateFrustumPlane(Vector3Add(pos, horizontal), Vector3Negate(right));
        p[FRUSTUM_TOP] = CreateFrustumPlane(Vector3Add(pos, vertical), Vector3Negate(up));
        p[FRUSTUM_BOTTOM] = CreateFrustumPlane(Vector3Subtract(pos, vertical), up);
    }

    // Perspective extents grow with depth, orthographic extents stay constant
    for (int i = 0; i < 2; i++)
    {
        float depth = (i == 0)? nearClip : farClip;
        Vector3 center = Vector3Add(pos, Vector3Scale(forward, depth));
        Vector3 x = Vector3Scale(horizontal, (perspective)? depth : 1.0f);
        Vector3 y = Vector3Scale(vertical, (perspective)? depth : 1.0f);
        Vector3 *corners = &frustum->corners[i*4];
        corners[0] = Vector3Subtract(Vector3Add(center, y), x);
        corners[1] = Vector3Add(Vector3Add(center, y), x);
        corners[2] = Vector3Add(Vector3Subtract(center, y), x);
        corners[3] = Vector3Subtract(Vector3Subtract(center, y), x);
    }
    return true;
}

// Check if an axis-aligned bounding box is potentially visible inside the frustum
static bool CheckCollisionFrustumBox(const Frustum *frustum, BoundingBox bounds)
{
    Vector3 center = Vector3Scale(Vector3Add(bounds.min, bounds.max), 0.5f);
    Vector3 halfSize = Vector3Scale(Vector3Subtract(bounds.max, bounds.min), 0.5f);

    for (int i = 0; i < FRUSTUM_COUNT; i++)
    {
        FrustumPlane plane = frustum->planes[i];
        Vector3 n = plane.normal;
        float distance = Vector3DotProduct(n, center) + plane.distance;
        float radius = fabsf(n.x)*halfSize.x + fabsf(n.y)*halfSize.y + fabsf(n.z)*halfSize.z;

        // Reject only if the entire box lies outside this plane
        if ((distance + radius) < -FRUSTUM_EPSILON) return false;
    }

    return true;
}

static void DrawFrustum(const Frustum *frustum, Color color)
{
    const Vector3 *corners = frustum->corners;
    for (int i = 0; i < 4; i++)
    {
        int next = (i + 1) % 4;
        DrawLine3D(corners[i], corners[next], color);
        DrawLine3D(corners[i + 4], corners[next + 4], color);
        DrawLine3D(corners[i], corners[i + 4], color);
    }
}
