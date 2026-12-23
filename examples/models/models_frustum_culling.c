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
*   Copyright (c) 2026 LuisR385 (Kojima Ryoichi)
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
    FRUSTUM_NEAR = 0,
    FRUSTUM_FAR,
    FRUSTUM_LEFT,
    FRUSTUM_RIGHT,
    FRUSTUM_TOP,
    FRUSTUM_BOTTOM,
    FRUSTUM_COUNT
} FrustumSide;

// Plane represented by the equation: dot(normal, point) + distance = 0
typedef struct FrustumPlane {
    // Unit normal pointing into the frustum
    Vector3 normal;
    float distance;
} FrustumPlane;

// Camera viewing volume defined by six inward-facing planes
typedef struct Frustum {
    FrustumPlane planes[FRUSTUM_COUNT];
} Frustum;

// Object used for frustum culling demonstration
typedef struct DemoObject {
    Vector3 position;
    BoundingBox bounds;
} DemoObject;

//----------------------------------------------------------------------------------
// Global Variables Definition
//----------------------------------------------------------------------------------
static DemoObject objects[OBJECT_COUNT] = { 0 };

//----------------------------------------------------------------------------------
// Module Functions Declaration
//----------------------------------------------------------------------------------
static FrustumPlane CreateFrustumPlane(Vector3 point, Vector3 normal);
static float GetPlaneDistance(FrustumPlane plane, Vector3 point);
static float GetProjectedRadius(Vector3 normal, Vector3 halfSize);

static bool UpdateFrustum(Frustum *frustum, Camera3D camera, float aspect, float nearClip, float farClip);

static bool CheckCollisionFrustumBox(const Frustum *frustum, BoundingBox bounds);

// Calculate the intersection point of three planes
static Vector3 GetPlaneIntersection(FrustumPlane a, FrustumPlane b, FrustumPlane c);

// Draw frustum wireframe using its eight corners
static void DrawFrustum(const Frustum *frustum, Color color);

static void InitObjects(void);

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const int screenWidth = 1280;
    const int screenHeight = 720;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);

    InitWindow(screenWidth, screenHeight, "raylib [models] example - frustum culling");

    // Set clipping planes for easier frustum visualization
    rlSetClipPlanes(0.1f, 100.0f);

    // Define the camera to look into our 3d world
    Camera3D camera = { 0 };
    camera.position = (Vector3){ 0.0f, 8.0f, 15.0f };
    camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    // Frustum culling variables
    Frustum frustum = { 0 };
    bool enableCulling = true;
    bool freezeFrustum = false;
    bool debugBounds = false;
    bool frustumValid = false;
    bool debugFrustum = false;

    // Initialize a grid of objects with precomputed bounding boxes
    InitObjects();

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

        // Switch between perspective and orthographic projection
        if (IsKeyPressed(KEY_P))
        {
            bool perspective = (camera.projection == CAMERA_PERSPECTIVE);
            camera.projection = (perspective)? CAMERA_ORTHOGRAPHIC : CAMERA_PERSPECTIVE;

            // Use degrees for perspective and world units for orthographic height
            camera.fovy = (perspective)? 30.0f : 60.0f;
        }

        UpdateCamera(&camera, CAMERA_FREE);

        // Adjust vertical FOV (degrees) or orthographic height (world units)
        float step = (camera.projection == CAMERA_PERSPECTIVE)? 45.0f : 20.0f;
        if (IsKeyDown(KEY_UP)) camera.fovy += step*GetFrameTime();
        if (IsKeyDown(KEY_DOWN)) camera.fovy -= step*GetFrameTime();
        camera.fovy = Clamp(camera.fovy, 5.0f, 120.0f);

        // Update frustum planes using current camera parameters
        // Freeze the frustum to inspect it from another camera position
        if (!freezeFrustum || !frustumValid)
        {
            // Match the render framebuffer aspect ratio and clipping distances
            float aspect = (GetRenderHeight() > 0)? (float)GetRenderWidth()/GetRenderHeight() : 0.0f;
            frustumValid = UpdateFrustum(&frustum, camera, aspect, rlGetCullDistanceNear(), rlGetCullDistanceFar());
        }

        // Reset per-frame object counters
        int drawn = 0;
        int culled = 0;
        //----------------------------------------------------------------------------------
        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();
        ClearBackground(WHITE);
        BeginMode3D(camera);
        DrawGrid(GRID_SIZE*3, 1.0f);

        // Draw objects potentially visible inside the frustum
        for (int i = 0; i < OBJECT_COUNT; i++)
        {
            DemoObject *obj = &objects[i];

            // Render all objects if the frustum is invalid
            bool visible = !frustumValid || CheckCollisionFrustumBox(&frustum, obj->bounds);

            // Skip objects completely outside any frustum plane
            if (enableCulling && !visible)
            {
                culled++;

                // Draw culled object bounds for debugging
                if (debugBounds) DrawBoundingBox(obj->bounds, RED);
                continue;
            }

            // Highlight objects according to their frustum visibility
            DrawCube(obj->position, 1.0f, 1.0f, 1.0f, (visible)? SKYBLUE : GRAY);
            drawn++;
        }

        // Draw frustum wireframe for debugging
        if (debugFrustum && frustumValid) DrawFrustum(&frustum, RED);

        EndMode3D();

        // Draw frustum culling statistics
        DrawRectangle(10, 10, 350, 300, Fade(BLACK, 0.85f));
        DrawFPS(20, 20);
        DrawText("FRUSTUM CULLING", 20, 50, 22, WHITE);
        DrawText(TextFormat("Total  : %d", OBJECT_COUNT), 20, 85, 20, WHITE);
        DrawText(TextFormat("Submitted : %d", drawn), 20, 110, 20, GREEN);
        DrawText(TextFormat("Culled : %d", culled), 20, 135, 20, RED);

        // Percentage of object draw submissions skipped by CPU culling
        DrawText(TextFormat("Culling ratio : %.1f%%", 100.0f*culled/OBJECT_COUNT),
            20, 160, 20, SKYBLUE);

        // Draw current culling and frustum states
        DrawText(TextFormat("Culling [C] : %s", (enableCulling)? "ON" : "OFF"),
            20, 190, 18, WHITE);
        DrawText(TextFormat("Freeze  [F] : %s", (freezeFrustum)? "ON" : "OFF"),
            20, 215, 18, WHITE);

        // Draw frustum wireframe state
        DrawText(TextFormat("Wireframe [V] : %s", (debugFrustum)? "ON" : "OFF"), 20, 240, 18, WHITE);

        // Display projection and its current vertical extent
        DrawText(TextFormat("%s: %.1f", (camera.projection == CAMERA_PERSPECTIVE)?
            "FOV (deg)" : "Ortho height", camera.fovy), 20, 265, 18, WHITE);

        // Draw available controls
        DrawText("[B] Bounds  [P] Projection  [UP/DOWN] FOV/Height",
            20, GetScreenHeight() - 30, 18, WHITE);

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
    // Normalize the normal to obtain signed distances in world-space units
    normal = Vector3Normalize(normal);

    // Plane equation: Ax + By + Cz + D = 0
    // Calculate D using a known point on the plane
    return (FrustumPlane) { normal, -Vector3DotProduct(normal, point) };
}

// Get signed distance from a point to a plane
// NOTE: Positive values are on the inward side of this plane, negative values outside
static float GetPlaneDistance(FrustumPlane plane, Vector3 point)
{
    return Vector3DotProduct(plane.normal, point) + plane.distance;
}

// Calculate the projected radius of an AABB along a plane normal
static float GetProjectedRadius(Vector3 normal, Vector3 halfSize)
{
    // Project each half-extent onto the plane normal and sum their contributions
    return fabsf(normal.x)*halfSize.x +
        fabsf(normal.y)*halfSize.y +
        fabsf(normal.z)*halfSize.z;
}

// Update frustum planes from camera parameters
static bool UpdateFrustum(Frustum *frustum, Camera3D camera, float aspect, float nearClip, float farClip)
{
    // Validate camera and clipping parameters
    if ((frustum == NULL) || !isfinite(aspect) || !isfinite(nearClip) ||
        !isfinite(farClip) || !isfinite(camera.fovy)) return false;
    if ((aspect <= 0.0f) || (nearClip <= 0.0f) ||
        (farClip <= nearClip) || (camera.fovy <= 0.0f)) return false;
    if ((camera.projection != CAMERA_PERSPECTIVE) &&
        (camera.projection != CAMERA_ORTHOGRAPHIC)) return false;
    if ((camera.projection == CAMERA_PERSPECTIVE) &&
        (camera.fovy >= 180.0f)) return false;

    // Reject non-finite camera vectors before constructing the basis
    Vector3 vectors[] = { camera.position, camera.target, camera.up };
    for (int i = 0; i < 3; i++)
        if (!isfinite(vectors[i].x) || !isfinite(vectors[i].y) || !isfinite(vectors[i].z)) return false;

    // Calculate camera forward direction
    Vector3 direction = Vector3Subtract(camera.target, camera.position);

    // Avoid normalizing a zero-length direction vector
    if (Vector3LengthSqr(direction) <= 1.0e-12f) return false;

    // Calculate an orthonormal camera basis
    Vector3 forward = Vector3Normalize(direction);
    Vector3 right = Vector3CrossProduct(forward, camera.up);

    // NOTE: Forward and up vectors must not be parallel
    if (Vector3LengthSqr(right) <= 1.0e-12f) return false;
    right = Vector3Normalize(right);

    // Recalculate up vector to ensure perpendicular camera axes
    Vector3 up = Vector3Normalize(Vector3CrossProduct(right, forward));
    Vector3 pos = camera.position;
    FrustumPlane *p = frustum->planes;

    // Calculate near and far clipping planes
    // NOTE: All plane normals point towards the inside of the frustum
    p[FRUSTUM_NEAR] = CreateFrustumPlane(
        Vector3Add(pos, Vector3Scale(forward, nearClip)), forward);
    p[FRUSTUM_FAR] = CreateFrustumPlane(
        Vector3Add(pos, Vector3Scale(forward, farClip)), Vector3Negate(forward));
    bool perspective = (camera.projection == CAMERA_PERSPECTIVE);

    // Calculate vertical and horizontal frustum extents
    // NOTE: For perspective projection, h is the half-height at unit depth
    // For orthographic projection, h is the actual half-height in world units
    float h = (perspective)? tanf(camera.fovy*DEG2RAD*0.5f) : camera.fovy*0.5f;
    Vector3 horizontal = Vector3Scale(right, h*aspect);
    Vector3 vertical = Vector3Scale(up, h);
    if (perspective)
    {
        // Perspective frustum: Side planes pass through the camera position
        // Plane normals are calculated using cross products of boundary directions
        p[FRUSTUM_LEFT] = CreateFrustumPlane(
            pos, Vector3CrossProduct(Vector3Subtract(forward, horizontal), up));
        p[FRUSTUM_RIGHT] = CreateFrustumPlane(
            pos, Vector3CrossProduct(up, Vector3Add(forward, horizontal)));
        p[FRUSTUM_TOP] = CreateFrustumPlane(
            pos, Vector3CrossProduct(Vector3Add(forward, vertical), right));
        p[FRUSTUM_BOTTOM] = CreateFrustumPlane(
            pos, Vector3CrossProduct(right, Vector3Subtract(forward, vertical)));
    }
    else
    {
        // Orthographic frustum: Opposite side planes are parallel
        // Plane positions are offset by the horizontal and vertical half-extents
        p[FRUSTUM_LEFT] = CreateFrustumPlane(
            Vector3Subtract(pos, horizontal), right);
        p[FRUSTUM_RIGHT] = CreateFrustumPlane(
            Vector3Add(pos, horizontal), Vector3Negate(right));
        p[FRUSTUM_TOP] = CreateFrustumPlane(
            Vector3Add(pos, vertical), Vector3Negate(up));
        p[FRUSTUM_BOTTOM] = CreateFrustumPlane(
            Vector3Subtract(pos, vertical), up);
    }
    return true;
}

// Check if an axis-aligned bounding box is potentially visible inside the frustum
static bool CheckCollisionFrustumBox(const Frustum *frustum, BoundingBox bounds)
{
    // Calculate AABB center and half-extents
    Vector3 center = Vector3Scale(Vector3Add(bounds.min, bounds.max), 0.5f);
    Vector3 halfSize = Vector3Scale(Vector3Subtract(bounds.max, bounds.min), 0.5f);

    // Test AABB against all six frustum planes
    for (int i = 0; i < FRUSTUM_COUNT; i++)
    {
        FrustumPlane plane = frustum->planes[i];

        // Calculate signed distance from box center to plane
        float distance = GetPlaneDistance(plane, center);

        // Calculate box radius projected onto the plane normal
        float radius = GetProjectedRadius(plane.normal, halfSize);

        // Reject box if its furthest point along the normal is outside the plane
        // NOTE: Early rejection avoids testing the remaining planes
        if ((distance + radius) < -FRUSTUM_EPSILON) return false;
    }

    // Box is inside or potentially intersecting the frustum
    return true;
}

// Initialize demo objects arranged in a regular grid
static void InitObjects(void)
{
    for (int z = 0; z < GRID_SIZE; z++)
    {
        for (int x = 0; x < GRID_SIZE; x++)
        {
            int index = z*GRID_SIZE + x;

            // Calculate object position on the XZ plane
            Vector3 pos = {
                (x - GRID_SIZE/2)*3.0f,
                0.5f,
                (z - GRID_SIZE/2)*3.0f
            };
            Vector3 half = { 0.5f, 0.5f, 0.5f };

            // Precompute world-space AABB for a unit cube
            // NOTE: Objects are static, so bounds only need to be calculated once
            objects[index] = (DemoObject){
                pos,
                {
                    Vector3Subtract(pos, half),
                    Vector3Add(pos, half)
                }
            };
        }
    }
}

// Calculate the intersection point of three planes
static Vector3 GetPlaneIntersection(FrustumPlane a, FrustumPlane b, FrustumPlane c)
{
    // Calculate cross products between plane normals
    Vector3 bc = Vector3CrossProduct(b.normal, c.normal);
    Vector3 ca = Vector3CrossProduct(c.normal, a.normal);
    Vector3 ab = Vector3CrossProduct(a.normal, b.normal);

    // Calculate determinant of the plane system
    float determinant = Vector3DotProduct(a.normal, bc);

    // NOTE: A near-zero determinant indicates no unique intersection
    if (fabsf(determinant) < 1.0e-6f) return (Vector3) { 0 };

    // Solve the intersection using the plane equation: dot(n, p) + d = 0
    Vector3 point = Vector3Add(
        Vector3Add(Vector3Scale(bc, -a.distance), Vector3Scale(ca, -b.distance)),
        Vector3Scale(ab, -c.distance));
    return Vector3Scale(point, 1.0f/determinant);
}

// Draw frustum wireframe from the intersection of its six planes
static void DrawFrustum(const Frustum *frustum, Color color)
{
    const FrustumPlane *p = frustum->planes;

    // Calculate the eight corners of the frustum
    // NOTE: Each corner is defined by the intersection of three planes
    Vector3 corners[8] = {
        GetPlaneIntersection(p[FRUSTUM_NEAR], p[FRUSTUM_LEFT],  p[FRUSTUM_TOP]),
        GetPlaneIntersection(p[FRUSTUM_NEAR], p[FRUSTUM_RIGHT], p[FRUSTUM_TOP]),
        GetPlaneIntersection(p[FRUSTUM_NEAR], p[FRUSTUM_RIGHT], p[FRUSTUM_BOTTOM]),
        GetPlaneIntersection(p[FRUSTUM_NEAR], p[FRUSTUM_LEFT],  p[FRUSTUM_BOTTOM]),
        GetPlaneIntersection(p[FRUSTUM_FAR],  p[FRUSTUM_LEFT],  p[FRUSTUM_TOP]),
        GetPlaneIntersection(p[FRUSTUM_FAR],  p[FRUSTUM_RIGHT], p[FRUSTUM_TOP]),
        GetPlaneIntersection(p[FRUSTUM_FAR],  p[FRUSTUM_RIGHT], p[FRUSTUM_BOTTOM]),
        GetPlaneIntersection(p[FRUSTUM_FAR],  p[FRUSTUM_LEFT],  p[FRUSTUM_BOTTOM])
    };

    // Draw near and far plane edges, then connect corresponding corners
    for (int i = 0; i < 4; i++)
    {
        int next = (i + 1) % 4;
        DrawLine3D(corners[i], corners[next], color);
        DrawLine3D(corners[i + 4], corners[next + 4], color);
        DrawLine3D(corners[i], corners[i + 4], color);
    }
}
