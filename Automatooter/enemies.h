#ifndef ENEMIES_H
#define ENEMIES_H

#include "raylib.h"

#define GRID_COLS 80
#define GRID_ROWS 50
#define CELL_SIZE 10

typedef enum EnemyType {
    ENEMY_NONE = 0,
    ENEMY_DRONE,
    ENEMY_HEAVY
} EnemyType;

typedef struct EnemyCell {
    EnemyType type;
    int age;
    Vector2 pos;
    Vector2 target;
    float hp;
} EnemyCell;

typedef struct EnemyGrid {
    EnemyCell current[GRID_ROWS][GRID_COLS];
    EnemyCell next[GRID_ROWS][GRID_COLS];
    Vector2 origin;
    float stepTimer;
    float stepInterval;
} EnemyGrid;

void InitEnemyGrid(EnemyGrid *grid, Vector2 origin, float stepInterval);
void SeedGlider(EnemyGrid *grid, int topRow, int leftCol);
void UpdateEnemyGrid(EnemyGrid *grid, float dt);
void DrawEnemyGrid(const EnemyGrid *grid);
void DrawDebugGrid(const EnemyGrid *grid);
void KillCell(EnemyGrid *grid, int row, int col);

#endif
