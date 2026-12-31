/*******************************************************************************************
*
*   raylib [shapes] example - sorting race
*
*   Example complexity rating: [★★☆☆] 2/4
*
*   Example originally created with raylib 6.5, last time updated with raylib 6.5
*
*   Example contributed by bulle21 (@bulle21) and reviewed by Ramon Santamaria (@raysan5)
*
*   Example licensed under an unmodified zlib/libpng license, which is an OSI-certified,
*   BSD-like license that allows static linking with closed source software
*
*   Copyright (c) 2026 bulle21 (@bulle21)
*
********************************************************************************************/

#include "raylib.h"

#define VALUE_COUNT         50      // Values to sort, one bar each
#define SORTER_COUNT         3      // Bubble sort, Shell sort, quicksort
#define MAX_STEPS         4000      // Bubble sort needs 2450 steps at most for 50 values
#define STEPS_PER_FRAME      2      // Race speed

//----------------------------------------------------------------------------------
// Types and Structures Definition
//----------------------------------------------------------------------------------
// One step is one comparison or one swap
typedef struct Step {
    int a;                          // First index to swap
    int b;                          // Second index to swap (same as first for a comparison)
} Step;

typedef struct Sorter {
    const char *name;
    int values[VALUE_COUNT];
    Step steps[MAX_STEPS];          // Steps recorded while sorting
    int stepCount;
    int currentStep;                // Next step to replay on screen
} Sorter;

//----------------------------------------------------------------------------------
// Module Functions Declaration
//----------------------------------------------------------------------------------
static void StartRace(Sorter *sorters);                     // Shuffle values and record every sort
static void BubbleSort(Sorter *sorter);
static void ShellSort(Sorter *sorter);                      // As in "The C Programming Language" (Kernighan and Ritchie)
static void QuickSort(Sorter *sorter, int left, int right); // Hoare partition

static void RecordStep(Sorter *sorter, int a, int b);
static int CompareValues(Sorter *sorter, int a, int b);     // Compare two values, recorded as one step
static void SwapValues(int *values, int a, int b);

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "raylib [shapes] example - sorting race");

    static Sorter sorters[SORTER_COUNT] = { 0 };
    sorters[0].name = "BUBBLE";
    sorters[1].name = "SHELL";
    sorters[2].name = "QUICK";

    bool finished = false;
    bool paused = false;

    StartRace(sorters);

    SetTargetFPS(60);               // Set our game to run at 60 frames-per-second
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        // Update
        //----------------------------------------------------------------------------------
        if (IsKeyPressed(KEY_SPACE))
        {
            if (finished) StartRace(sorters);
            else paused = !paused;
        }

        if (!paused)
        {
            finished = true;

            for (int i = 0; i < SORTER_COUNT; i++)
            {
                Sorter *sorter = &sorters[i];

                // Replay recorded steps, same number for every sort
                for (int s = 0; (s < STEPS_PER_FRAME) && (sorter->currentStep < sorter->stepCount); s++)
                {
                    Step step = sorter->steps[sorter->currentStep];
                    SwapValues(sorter->values, step.a, step.b);
                    sorter->currentStep++;
                }

                if (sorter->currentStep < sorter->stepCount) finished = false;
            }
        }
        //----------------------------------------------------------------------------------

        // Draw
        //----------------------------------------------------------------------------------
        BeginDrawing();

            ClearBackground(RAYWHITE);

            for (int i = 0; i < SORTER_COUNT; i++)
            {
                int posX = 13 + i*262;
                bool done = (sorters[i].currentStep == sorters[i].stepCount);

                const char *stepsText = TextFormat("%i steps", sorters[i].currentStep);

                // Center texts over the bars
                DrawText(sorters[i].name, posX + (VALUE_COUNT*5 - MeasureText(sorters[i].name, 20))/2, 20, 20, done? DARKGREEN : DARKGRAY);
                DrawText(stepsText, posX + (VALUE_COUNT*5 - MeasureText(stepsText, 10))/2, 44, 10, GRAY);

                for (int j = 0; j < VALUE_COUNT; j++)
                {
                    int height = sorters[i].values[j]*7;
                    DrawRectangle(posX + j*5, 420 - height, 4, height, done? DARKGREEN : MAROON);
                }
            }

            if (finished) DrawText("Press SPACE for a new race", 13, 430, 10, DARKGRAY);
            else if (paused) DrawText("PAUSED, press SPACE to resume", 13, 430, 10, DARKGRAY);
            else DrawText("Press SPACE to pause", 13, 430, 10, DARKGRAY);

        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    CloseWindow();        // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}

//----------------------------------------------------------------------------------
// Module Functions Definition
//----------------------------------------------------------------------------------
// Shuffle values and record every sort
static void StartRace(Sorter *sorters)
{
    int *sequence = LoadRandomSequence(VALUE_COUNT, 1, VALUE_COUNT);

    for (int i = 0; i < SORTER_COUNT; i++)
    {
        sorters[i].stepCount = 0;
        sorters[i].currentStep = 0;
        for (int j = 0; j < VALUE_COUNT; j++) sorters[i].values[j] = sequence[j];
    }

    BubbleSort(&sorters[0]);
    ShellSort(&sorters[1]);
    QuickSort(&sorters[2], 0, VALUE_COUNT - 1);

    // Restore shuffled values, recorded steps are replayed on them
    for (int i = 0; i < SORTER_COUNT; i++)
    {
        for (int j = 0; j < VALUE_COUNT; j++) sorters[i].values[j] = sequence[j];
    }

    UnloadRandomSequence(sequence);
}

static void BubbleSort(Sorter *sorter)
{
    for (int i = VALUE_COUNT - 1; i > 0; i--)
    {
        for (int j = 0; j < i; j++)
        {
            if (CompareValues(sorter, sorter->values[j], sorter->values[j + 1]) > 0)
            {
                RecordStep(sorter, j, j + 1);
                SwapValues(sorter->values, j, j + 1);
            }
        }
    }
}

static void ShellSort(Sorter *sorter)
{
    for (int gap = VALUE_COUNT/2; gap > 0; gap /= 2)
    {
        for (int i = gap; i < VALUE_COUNT; i++)
        {
            for (int j = i - gap; (j >= 0) && (CompareValues(sorter, sorter->values[j], sorter->values[j + gap]) > 0); j -= gap)
            {
                RecordStep(sorter, j, j + gap);
                SwapValues(sorter->values, j, j + gap);
            }
        }
    }
}

static void QuickSort(Sorter *sorter, int left, int right)
{
    if (left >= right) return;

    int i = left;
    int j = right;
    int pivot = sorter->values[(left + right)/2];

    while (i <= j)
    {
        while (CompareValues(sorter, sorter->values[i], pivot) < 0) i++;
        while (CompareValues(sorter, sorter->values[j], pivot) > 0) j--;

        if (i <= j)
        {
            if (i < j)
            {
                RecordStep(sorter, i, j);
                SwapValues(sorter->values, i, j);
            }

            i++;
            j--;
        }
    }

    QuickSort(sorter, left, j);
    QuickSort(sorter, i, right);
}

static void RecordStep(Sorter *sorter, int a, int b)
{
    if (sorter->stepCount < MAX_STEPS)
    {
        sorter->steps[sorter->stepCount] = (Step){ a, b };
        sorter->stepCount++;
    }
}

// Compare two values, recorded as one step
static int CompareValues(Sorter *sorter, int a, int b)
{
    RecordStep(sorter, 0, 0);

    return a - b;
}

static void SwapValues(int *values, int a, int b)
{
    int temp = values[a];
    values[a] = values[b];
    values[b] = temp;
}
