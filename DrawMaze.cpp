#include "DrawMaze.h"
#include "DxLib.h"

void DrawMaze(const Maze& maze)
{
    for (int y = 0; y < maze.GetHeight(); y++)
    {
        for (int x = 0; x < maze.GetWidth(); x++)
        {
            int color;
            switch (maze.GetCell(x, y).type)
            {
            case WALL:  color = GetColor(40, 40, 40); break;
            case ROAD:  color = GetColor(180, 0, 0); break;
            case SEARCH:color = GetColor(0, 255, 0); break;
            case START: color = GetColor(0, 0, 255); break;
            case GOAL:  color = GetColor(255, 255, 0); break;
            default:    color = GetColor(255, 255, 255);
            }

            DrawBox(x * CELL_SIZE, y * CELL_SIZE,
                (x + 1) * CELL_SIZE, (y + 1) * CELL_SIZE,
                color, TRUE);

            const Cell& cell = maze.GetCell(x, y);

            // On small cells, skip order labels to keep rendering legible.
            if (CELL_SIZE >= 16 && cell.visitOrder != -1)
            {
                DrawFormatString(
                    x * CELL_SIZE + 4,
                    y * CELL_SIZE + 2,
                    GetColor(255, 255, 255),
                    "%d",
                    cell.visitOrder
                );
            }
        }
    }
}
