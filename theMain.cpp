#include "DxLib.h"
#include "Maze.h"
#include "DrawMaze.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    constexpr int MAZE_W = 81;
    constexpr int MAZE_H = 61;
    constexpr int MOVE_STEP_INTERVAL = 5;
    constexpr int SCREEN_W = MAZE_W * CELL_SIZE + 20;

    ChangeWindowMode(TRUE);
    SetGraphMode(SCREEN_W, MAZE_H * CELL_SIZE + 20, 32);
    DxLib_Init();
    SetDrawScreen(DX_SCREEN_BACK);

    Maze maze(MAZE_W, MAZE_H);
    SearchAlgorithm algo = SEARCH_BFS;

    bool prevR = false;
    bool prevG = false;
    bool prevC = false;
    int moveFrameCounter = 0;

    while (ProcessMessage() == 0)
    {
        ClearDrawScreen();

        // 1. input
        char key[256];
        GetHitKeyStateAll(key);

        bool nowR = key[KEY_INPUT_R];
        bool nowG = key[KEY_INPUT_G];
        bool nowC = key[KEY_INPUT_C];

        // algorithm selection: cycle by C key (disabled while searching)
        if (!maze.IsSearching() && nowC && !prevC) {
            if (algo == SEARCH_BFS) {
                algo = SEARCH_DIJKSTRA;
            }
            else if (algo == SEARCH_DIJKSTRA) {
                algo = SEARCH_ASTAR;
            }
            else {
                algo = SEARCH_BFS;
            }
        }

        // 2. R: start search
        if (nowR && !prevR)
        {
            maze.InitSearch(algo);
        }

        // 3. G: regenerate maze
        if (nowG && !prevG)
        {
            maze.Regenerate();
        }

        // 4. keep previous key state
        prevR = nowR;
        prevG = nowG;
        prevC = nowC;

        // 5. update search
        if (maze.IsSearching())
        {
            moveFrameCounter = 0;
            maze.StepSearch();
        }
        else if (maze.IsGoalFound())
        {
            moveFrameCounter++;
            if (moveFrameCounter >= MOVE_STEP_INTERVAL)
            {
                maze.StepMoveStartToGoal();
                moveFrameCounter = 0;
            }
        }
        else
        {
            moveFrameCounter = 0;
        }

        // 6. draw
        DrawMaze(maze);

        unsigned int color = GetColor(255, 255, 255);
        if (algo == SEARCH_BFS)      DrawString(10, 10, "Mode: BFS (C)", color);
        if (algo == SEARCH_DIJKSTRA) DrawString(10, 10, "Mode: Dijkstra (C)", color);
        if (algo == SEARCH_ASTAR)    DrawString(10, 10, "Mode: A* (C)", color);

        const char* help1 = "R: Start Search";
        const char* help2 = "G: Regenerate Maze";
        int helpX1 = SCREEN_W - GetDrawStringWidth(help1, -1) - 10;
        int helpX2 = SCREEN_W - GetDrawStringWidth(help2, -1) - 10;
        DrawString(helpX1, 10, help1, color);
        DrawString(helpX2, 30, help2, color);

        ScreenFlip();
    }
    DxLib_End();
    return 0;
}
