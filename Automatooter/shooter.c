#include "raylib.h"
#include "enemies.h"
#include <stdio.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 800
#define NUMBER_OF_BULLETS 100

typedef struct Player {
    Vector2 position;
    float speed;
    Texture2D texture;
    float fireCooldown;
} Player;

typedef struct Star {
    Vector2 position;
    float speed;
    float size;
} Star;

typedef struct Bullet {
    Vector2 position;
    Vector2 velocity;
    bool active;
    Texture2D texture;
} Bullet;

Bullet bullets[NUMBER_OF_BULLETS] = {0};
Texture2D BulletTexture = {0};

void InitPlayer(Player *player, const char *texturePath, Vector2 startPosition, float speed)
{
    player->position = startPosition;
    player->speed = speed;
    player->texture = LoadTexture(texturePath);
    player->fireCooldown = 0.0f;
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
    if (IsKeyDown(KEY_UP) && player->position.y > 0)
    {
        player->position.y -= player->speed * deltaTime;
        
    }
    if (IsKeyDown(KEY_DOWN) && player->position.y < WINDOW_HEIGHT)
    {
        player->position.y += player->speed * deltaTime;
        
    }

    if (IsKeyDown(KEY_SPACE))
    {
        if (player->fireCooldown <= 0.0f)
        {
            player->fireCooldown = 0.2f; // Cooldown of 0.2 seconds
            // Fire a bullet
            for (int i = 0; i < 100; i++)
            {
                if (!bullets[i].active)
                {
                    bullets[i].active = true;
                    bullets[i].position = (Vector2){player->position.x, player->position.y - player->texture.height / 2};
                    bullets[i].velocity = (Vector2){0, -400}; // Upwards
                    bullets[i].texture = BulletTexture;
                    break;
                }
            }
        }
    }
    player->fireCooldown -= deltaTime;
}

void UpdateBullets(float deltaTime, EnemyGrid *enemyGrid)
{
    for (int i = 0; i < NUMBER_OF_BULLETS; i++)
    {
        if (bullets[i].active)
        {
            bullets[i].position.y += bullets[i].velocity.y * deltaTime;
            // Deactivate bullet if it goes off-screen
            if (bullets[i].position.y < 0)
            {
                bullets[i].active = false;
            }

            // Check for collisions with enemies
            for (int r = 0; r < GRID_ROWS; r++)
            {
                for (int c = 0; c < GRID_COLS; c++)
                {
                    EnemyCell *cell = &enemyGrid->current[r][c];
                    if (cell->type != ENEMY_NONE)
                    {   
                        Rectangle enemyRect = {cell->pos.x - CELL_SIZE / 2, cell->pos.y - CELL_SIZE / 2, CELL_SIZE, CELL_SIZE};
                        Rectangle bulletRect = {bullets[i].position.x - bullets[i].texture.width / 2, bullets[i].position.y - bullets[i].texture.height / 2, bullets[i].texture.width, bullets[i].texture.height};
                        if (CheckCollisionRecs(enemyRect, bulletRect))
                        {
                           KillCell(enemyGrid, r, c);
                            bullets[i].active = false;
                        }
                    }
                }
            }    
        }
    }
}

void RenderBullets()
{
    for (int i = 0; i < NUMBER_OF_BULLETS; i++)
    {
        if (bullets[i].active)
        {
            DrawTexturePro(bullets[i].texture, (Rectangle){0, 0, bullets[i].texture.width, bullets[i].texture.height}, (Rectangle){bullets[i].position.x - bullets[i].texture.width / 2, bullets[i].position.y - bullets[i].texture.height / 2, bullets[i].texture.width, bullets[i].texture.height}, (Vector2){0, 0}, 0.0f, WHITE);
        }
    }
}

int main(void)
{
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Automatooter!");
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
    BulletTexture = LoadTexture("bullet01.png");
    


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
        UpdateBullets(deltaTime, &enemyGrid);
        BeginDrawing();
        ClearBackground(BLACK);
        //Update and draw stars
        RenderStars(stars, 100);
        RenderBullets();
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
    UnloadTexture(BulletTexture);

    CloseWindow();
    return 0;
}