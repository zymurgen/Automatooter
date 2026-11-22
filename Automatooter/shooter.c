#include "raylib.h"
#include <stdio.h>
#include <math.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 800

#define GRID_COLS 16
#define GRID_ROWS 8
#define CELL_SIZE 50

typedef enum EnemyType {
    ENEMY_NONE = 0,
    ENEMY_DRONE,
    ENEMY_HEAVY
} EnemyType;

typedef struct EnemyCell{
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

typedef struct Player {
    Vector2 position;
    float speed;
    Texture2D texture;
} Player;

typedef struct Star {
    Vector2 position;
    float speed;
    float size;
} Star;

static int CountAliveNeighbors(const EnemyGrid *grid, int row, int col) {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;

            int r = row + dr;
            int c = col + dc;

            // Här väljer vi fasta kanter (utanför rutnätet = dött).
            // Vill du ha wrap-around (toroid) kan du använda modulo istället.
            if (r >= 0 && r < GRID_ROWS && c >= 0 && c < GRID_COLS) {
                if (grid->current[r][c].type != ENEMY_NONE) {
                    count++;
                }
            }
        }
    }
    return count;
}

static Vector2 CellToWorldPos(const EnemyGrid *grid, int row, int col) {
    return (Vector2){
        grid->origin.x + col * CELL_SIZE + CELL_SIZE * 0.5f,
        grid->origin.y + row * CELL_SIZE + CELL_SIZE * 0.5f
    };
}

void StepEnemyGrid(EnemyGrid *grid) {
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
                // Behåll föregående position om cellen redan fanns, annars starta på målet
                out.pos = alive ? curr.pos : out.target;
            } else {
                out.type = ENEMY_NONE;
                out.pos = out.target;
            }

            grid->next[r][c] = out;
        }
    }

    // Kopiera next -> current
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            grid->current[r][c] = grid->next[r][c];
        }
    }
}

void UpdateEnemyGrid(EnemyGrid *grid, float dt) {
    grid->stepTimer += dt;
    if (grid->stepTimer >= grid->stepInterval) {
        grid->stepTimer -= grid->stepInterval;
        StepEnemyGrid(grid);
    }

    // Mjuk förflyttning mot rutnätets målpositioner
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

void DrawEnemyGrid(const EnemyGrid *grid) {
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            const EnemyCell *cell = &grid->current[r][c];
            if (cell->type == ENEMY_NONE) continue;

            Color color = (cell->type == ENEMY_HEAVY) ? ORANGE : RED;
            float radius = (cell->type == ENEMY_HEAVY) ? 16.0f : 12.0f;

            DrawCircleV(cell->pos, radius, color);
            // Byt ut DrawCircleV mot DrawTexturePro det finns sprite sheets
        }
    }
}


void InitPlayer(Player *player, const char *texturePath, Vector2 startPosition, float speed)
{
    player->position = startPosition;
    player->speed = speed;
    player->texture = LoadTexture(texturePath);
}

void RenderStars(Star stars[], int count)
{
    for (int i = 0; i < count; i++)
    {
        DrawCircleV(stars[i].position, stars[i].size, WHITE);
        stars[i].position.y += stars[i].speed;
        if (stars[i].position.y > WINDOW_HEIGHT)
        {
            stars[i].position.y = 0;
            stars[i].position.x = GetRandomValue(0, WINDOW_WIDTH);
        }
    }
}

void UpdatePlayer(Player *player, float deltaTime)
{
    if (IsKeyDown(KEY_LEFT) && player->position.x > 0)
    {
        player->position.x -= player->speed * deltaTime;
        
    }
    if (IsKeyDown(KEY_RIGHT) && player->position.x < WINDOW_WIDTH)
    {
        player->position.x += player->speed * deltaTime;
        
    }
}

static void InitEnemyGrid(EnemyGrid *grid, Vector2 origin, float stepInterval) {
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

static void SpawnCell(EnemyGrid *grid, int row, int col) {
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

static void SeedGlider(EnemyGrid *grid, int topRow, int leftCol) {
    SpawnCell(grid, topRow + 0, leftCol + 1);
    SpawnCell(grid, topRow + 1, leftCol + 2);
    SpawnCell(grid, topRow + 2, leftCol + 0);
    SpawnCell(grid, topRow + 2, leftCol + 1);
    SpawnCell(grid, topRow + 2, leftCol + 2);
}

static void DrawDebugGrid(const EnemyGrid *grid) {
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            Vector2 pos = CellToWorldPos(grid, r, c);
            DrawRectangleLines(pos.x - CELL_SIZE/2, pos.y - CELL_SIZE/2, CELL_SIZE, CELL_SIZE, GRAY);
        }
    }
}



int main(void)
{
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "My first raylib window");
    SetTargetFPS(60);
    
    //Starscroller
    Star stars[100];
    for (int i = 0; i < 100; i++)
    {
        stars[i].position = (Vector2){GetRandomValue(0, WINDOW_WIDTH), GetRandomValue(0, WINDOW_HEIGHT)};
        float speed = GetRandomValue(1, 2);
        stars[i].speed = speed;
        stars[i].size = speed;
    }

    //Load textures
    Player player;
    InitPlayer(&player, "ship.png", (Vector2){WINDOW_WIDTH/2, WINDOW_HEIGHT-200}, 200.0f);


    // Initialize enemy grid
    EnemyGrid enemyGrid;
    InitEnemyGrid(&enemyGrid, (Vector2){0.0f, 60.0f}, 0.75f);
    SeedGlider(&enemyGrid, 1, 2); // Seed a glider
    SeedGlider(&enemyGrid, 2, 10); // Seed another glider

    bool showDebugGrid = false;

    while (!WindowShouldClose())
    {
        float deltaTime = GetFrameTime();

        if(IsKeyPressed(KEY_F1)) {
            showDebugGrid = !showDebugGrid;
        }

        UpdateEnemyGrid(&enemyGrid, deltaTime);

        BeginDrawing();
        ClearBackground(BLACK);
        //Update and draw stars
        RenderStars(stars, 100);

        if(showDebugGrid) {
            DrawDebugGrid(&enemyGrid);
        }

        DrawEnemyGrid(&enemyGrid);

        //update and draw player
        UpdatePlayer(&player, deltaTime);
        DrawTexturePro(player.texture, (Rectangle){0, 0, player.texture.width, player.texture.height}, (Rectangle){player.position.x - player.texture.width/2, player.position.y - player.texture.height/2, player.texture.width, player.texture.height}, (Vector2){0, 0}, 0.0f, WHITE);

        EndDrawing();
    }

    UnloadTexture(player.texture);

    CloseWindow();
    return 0;
}