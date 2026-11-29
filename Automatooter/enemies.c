#include "enemies.h"

#include <math.h>

static int CountAliveNeighbors(const EnemyGrid *grid, int row, int col)
{
    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;

            int r = row + dr;
            int c = col + dc;

            if (r >= 0 && r < GRID_ROWS && c >= 0 && c < GRID_COLS) {
                if (grid->current[r][c].type != ENEMY_NONE) {
                    count++;
                }
            }
        }
    }
    return count;
}

static Vector2 CellToWorldPos(const EnemyGrid *grid, int row, int col)
{
    return (Vector2){
        grid->origin.x + col * CELL_SIZE + CELL_SIZE * 0.5f,
        grid->origin.y + row * CELL_SIZE + CELL_SIZE * 0.5f
    };
}

static void StepEnemyGrid(EnemyGrid *grid)
{
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            int neighbors = CountAliveNeighbors(grid, r, c);
            EnemyCell curr = grid->current[r][c];
            bool alive = (curr.type != ENEMY_NONE);
            bool nextAlive = false;

            if (alive && (neighbors == 2 || neighbors == 3)) {
                nextAlive = true;
            } else if (!alive && neighbors == 3) {
                nextAlive = true;
            }

            EnemyCell out = {0};
            out.target = CellToWorldPos(grid, r, c);

            if (nextAlive) {
                out.age = alive ? curr.age + 1 : 1;
                out.type = (out.age >= 3) ? ENEMY_HEAVY : ENEMY_DRONE;
                out.hp = (out.type == ENEMY_HEAVY) ? 30.0f : 10.0f;
                out.pos = alive ? curr.pos : out.target;
            } else {
                out.type = ENEMY_NONE;
                out.pos = out.target;
            }

            grid->next[r][c] = out;
        }
    }

    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            grid->current[r][c] = grid->next[r][c];
        }
    }
}

void InitEnemyGrid(EnemyGrid *grid, Vector2 origin, float stepInterval)
{
    grid->origin = origin;
    grid->stepInterval = stepInterval;
    grid->stepTimer = 0.0f;

    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            Vector2 worldPos = CellToWorldPos(grid, r, c);
            grid->current[r][c] = (EnemyCell){
                .type = ENEMY_NONE,
                .age = 0,
                .pos = worldPos,
                .target = worldPos,
                .hp = 0.0f
            };
            grid->next[r][c] = grid->current[r][c];
        }
    }
}

static void SpawnCell(EnemyGrid *grid, int row, int col)
{
    if (row < 0 || row >= GRID_ROWS || col < 0 || col >= GRID_COLS) return;

    Vector2 worldPos = CellToWorldPos(grid, row, col);
    grid->current[row][col] = (EnemyCell){
        .type = ENEMY_DRONE,
        .age = 1,
        .pos = worldPos,
        .target = worldPos,
        .hp = 10.0f
    };
}

void KillCell(EnemyGrid *grid, int row, int col)
{
    if (row < 0 || row >= GRID_ROWS || col < 0 || col >= GRID_COLS) return;

    Vector2 worldPos = CellToWorldPos(grid, row, col);
    grid->current[row][col] = (EnemyCell){
        .type = ENEMY_NONE,
        .age = 0,
        .pos = worldPos,
        .target = worldPos,
        .hp = 0.0f
    };
}

void SeedGlider(EnemyGrid *grid, int topRow, int leftCol)
{
    SpawnCell(grid, topRow + 0, leftCol + 1);
    SpawnCell(grid, topRow + 1, leftCol + 2);
    SpawnCell(grid, topRow + 2, leftCol + 0);
    SpawnCell(grid, topRow + 2, leftCol + 1);
    SpawnCell(grid, topRow + 2, leftCol + 2);
}

void UpdateEnemyGrid(EnemyGrid *grid, float dt)
{
    grid->stepTimer += dt;
    if (grid->stepTimer >= grid->stepInterval) {
        grid->stepTimer -= grid->stepInterval;
        StepEnemyGrid(grid);
    }

    float moveSpeed = 8.0f;
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            EnemyCell *cell = &grid->current[r][c];
            if (cell->type != ENEMY_NONE) {
                float t = 1.0f - expf(-moveSpeed * dt);
                cell->pos.x += (cell->target.x - cell->pos.x) * t;
                cell->pos.y += (cell->target.y - cell->pos.y) * t;
            }
        }
    }
}

void DrawEnemyGrid(const EnemyGrid *grid)
{
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            const EnemyCell *cell = &grid->current[r][c];
            if (cell->type == ENEMY_NONE) continue;

            Color color = (cell->type == ENEMY_HEAVY) ? ORANGE : RED;
            float radius = (cell->type == ENEMY_HEAVY) ? 16.0f/2.0f : 12.0f/2.0f;
            DrawCircleV(cell->pos, radius, color);
        }
    }
}

void DrawDebugGrid(const EnemyGrid *grid)
{
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            Vector2 pos = CellToWorldPos(grid, r, c);
            DrawRectangleLines(pos.x - CELL_SIZE/2, pos.y - CELL_SIZE/2, CELL_SIZE, CELL_SIZE, GRAY);
        }
    }
}
