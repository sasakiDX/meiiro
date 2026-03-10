#include "Maze.h"
#include <cstdlib>
#include <ctime>
#include <climits>
#include <iostream>
#include <functional>

Maze::Maze(int w, int h)
    : width_(w), height_(h),
    pq_(CompareNode())
{
    srand((unsigned int)time(NULL));
    Regenerate();
}

void Maze::Regenerate()
{
    GenerateByDigging();

    Point s = FindRoadCell();
    Point g = FindRoadCell();

    startX_ = s.x;
    startY_ = s.y;
    goalX_ = g.x;
    goalY_ = g.y;
    originalStartX_ = startX_;
    originalStartY_ = startY_;

    cells_[startY_][startX_].type = START;
    cells_[goalY_][goalX_].type = GOAL;

    while (!bfsQueue_.empty()) bfsQueue_.pop();
    while (!pq_.empty()) pq_.pop();

    isSearching_ = false;
    goalFound_ = false;
}

void Maze::GenerateByDigging()
{
    cells_.assign(height_, std::vector<Cell>(width_));

    for (int y = 0; y < height_; y++)
    {
        for (int x = 0; x < width_; x++)
        {
            cells_[y][x].type = WALL;
            cells_[y][x].parent = { -1, -1 };
            cells_[y][x].distance = 0;
            cells_[y][x].visitOrder = -1;
            cells_[y][x].fixed = false;

            // random weight per cell (1-5)
            cells_[y][x].cost = 1 + (rand() % 5);
        }
    }

    const int dx[4] = { 1, 0, -1, 0 };
    const int dy[4] = { 0, 1, 0, -1 };

    std::function<void(int, int)> dig = [&](int x, int y)
        {
            cells_[y][x].type = ROAD;

            int dir[4] = { 0, 1, 2, 3 };
            for (int i = 3; i > 0; i--)
                std::swap(dir[i], dir[rand() % (i + 1)]);

            for (int i = 0; i < 4; i++)
            {
                int nx = x + dx[dir[i]] * 2;
                int ny = y + dy[dir[i]] * 2;

                if (!IsInside(nx, ny)) continue;
                if (cells_[ny][nx].type != WALL) continue;

                cells_[y + dy[dir[i]]][x + dx[dir[i]]].type = ROAD;
                dig(nx, ny);
            }
        };

    dig(1, 1);
}

void Maze::InitSearch(SearchAlgorithm algo)
{
    currentAlgo_ = algo;
    isSearching_ = true;
    goalFound_ = false;
    visitCounter_ = 0;

    while (!pq_.empty()) pq_.pop();
    while (!bfsQueue_.empty()) bfsQueue_.pop();

    for (int y = 0; y < height_; y++)
    {
        for (int x = 0; x < width_; x++)
        {
            cells_[y][x].distance = INT_MAX;
            cells_[y][x].visitOrder = -1;
            cells_[y][x].fixed = false;

            if (cells_[y][x].type == SEARCH) {
                cells_[y][x].type = ROAD;
            }
            if (cells_[y][x].type == PATH) {
                cells_[y][x].type = ROAD;
            }
        }
    }

    cells_[startY_][startX_].type = START;
    cells_[startY_][startX_].distance = 0;
    cells_[goalY_][goalX_].type = GOAL;
    originalStartX_ = startX_;
    originalStartY_ = startY_;

    if (algo == SEARCH_BFS) {
        bfsQueue_.push({ startX_, startY_, 0 });
    }
    else {
        pq_.push({ startX_, startY_, 0 });
    }
}

bool Maze::StepSearch()
{
    if (currentAlgo_ == SEARCH_BFS)
    {
        if (bfsQueue_.empty()) {
            isSearching_ = false;
            return false;
        }

        Node cur = bfsQueue_.front();
        bfsQueue_.pop();

        Cell& current = cells_[cur.y][cur.x];

        if (current.fixed) return false;

        current.fixed = true;
        current.visitOrder = visitCounter_++;

        if (cur.x == goalX_ && cur.y == goalY_)
        {
            Point p = { goalX_, goalY_ };
            while (!(p.x == startX_ && p.y == startY_))
            {
                if (cells_[p.y][p.x].type != GOAL) {
                    cells_[p.y][p.x].type = PATH;
                }
                p = cells_[p.y][p.x].parent;
            }
            isSearching_ = false;
            goalFound_ = true;
            return true;
        }

        static const int dx[4] = { 1, -1, 0, 0 };
        static const int dy[4] = { 0, 0, 1, -1 };

        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dx[i];
            int ny = cur.y + dy[i];

            if (!IsInside(nx, ny) || cells_[ny][nx].type == WALL) continue;

            Cell& next = cells_[ny][nx];
            if (next.fixed) continue;

            int newDist = current.distance + 1;

            if (newDist < next.distance) {
                next.distance = newDist;
                next.parent = { cur.x, cur.y };

                if (next.type == ROAD) {
                    next.type = SEARCH;
                }

                bfsQueue_.push({ nx, ny, 0 });
            }
        }
        return false;
    }
    else
    {
        if (pq_.empty()) {
            isSearching_ = false;
            return false;
        }

        Node cur = pq_.top();
        pq_.pop();

        Cell& current = cells_[cur.y][cur.x];

        if (current.fixed) return false;

        current.fixed = true;
        current.visitOrder = visitCounter_++;

        if (cur.x == goalX_ && cur.y == goalY_)
        {
            Point p = { goalX_, goalY_ };
            while (!(p.x == startX_ && p.y == startY_))
            {
                if (cells_[p.y][p.x].type != GOAL) {
                    cells_[p.y][p.x].type = PATH;
                }
                p = cells_[p.y][p.x].parent;
            }
            isSearching_ = false;
            goalFound_ = true;
            return true;
        }

        static const int dx[4] = { 1, -1, 0, 0 };
        static const int dy[4] = { 0, 0, 1, -1 };

        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dx[i];
            int ny = cur.y + dy[i];

            if (!IsInside(nx, ny) || cells_[ny][nx].type == WALL) continue;

            Cell& next = cells_[ny][nx];
            if (next.fixed) continue;

            int weight = next.cost;
            int newDist = current.distance + weight;

            int comparisonDist = newDist;

            if (currentAlgo_ == SEARCH_ASTAR) {
                int h = std::abs(nx - goalX_) + std::abs(ny - goalY_);
                comparisonDist = newDist + h;
            }

            if (comparisonDist < next.distance) {
                next.distance = comparisonDist;
                next.parent = { cur.x, cur.y };

                if (next.type == ROAD) {
                    next.type = SEARCH;
                }

                pq_.push({ nx, ny, comparisonDist });
            }
        }
        return false;
    }
}

bool Maze::StepMoveStartToGoal()
{
    if (isSearching_ || !goalFound_) {
        return false;
    }

    if (startX_ == goalX_ && startY_ == goalY_) {
        startX_ = originalStartX_;
        startY_ = originalStartY_;
        cells_[startY_][startX_].type = START;
        cells_[goalY_][goalX_].type = GOAL;
        goalFound_ = false;
        return false;
    }

    static const int dx[4] = { 1, -1, 0, 0 };
    static const int dy[4] = { 0, 0, 1, -1 };

    int nextX = -1;
    int nextY = -1;

    for (int i = 0; i < 4; i++)
    {
        const int nx = startX_ + dx[i];
        const int ny = startY_ + dy[i];

        if (!IsInside(nx, ny)) {
            continue;
        }

        const Cell& candidate = cells_[ny][nx];
        if (candidate.type != PATH && candidate.type != GOAL) {
            continue;
        }

        if (candidate.parent.x == startX_ && candidate.parent.y == startY_)
        {
            nextX = nx;
            nextY = ny;
            break;
        }
    }

    if (nextX == -1) {
        return false;
    }

    cells_[startY_][startX_].type = PATH;

    startX_ = nextX;
    startY_ = nextY;

    if (startX_ == goalX_ && startY_ == goalY_) {
        cells_[startY_][startX_].type = GOAL;
    }
    else {
        cells_[startY_][startX_].type = START;
    }

    return true;
}

bool Maze::IsInside(int x, int y) const
{
    return x >= 0 && y >= 0 && x < width_ && y < height_;
}

Point Maze::FindRoadCell()
{
    while (true)
    {
        int x = rand() % width_;
        int y = rand() % height_;

        if (cells_[y][x].type == ROAD)
            return { x, y };
    }
}

bool Maze::IsWall(int x, int y) const
{
    return x < 0 || y < 0 || x >= width_ || y >= height_
        || cells_[y][x].type == WALL;
}
