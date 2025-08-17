#include "raylib.h" 
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600

#define MAX_STARS 100
#define MAX_ASTEROIDS 50
#define MAX_PARTICLES 100

#define LEVEL_UP_SCORE 100
#define MAX_LEVEL 10

#define ASTEROID_SPEED_BASE 2.0f
#define ASTEROID_SPEED_INCREMENT 0.25f
#define MAX_ASTEROID_SPEED 8.0f

#define ASTEROID_RADIUS_MIN 15
#define ASTEROID_RADIUS_MAX 25
#define ASTEROIDS_PER_LEVEL 1

#define PARTICLE_GRAVITY 0.15f
#define PARTICLE_MAX_SPEED 6.0f
#define PARTICLE_MIN_SPEED 2.0f
#define PARTICLE_LIFE 1.0f
#define PARTICLE_SIZE 3

#define PLAYER_RADIUS 20
#define PLAYER_SPEED 5

typedef struct Star {
    Vector2 position;
    float speed;
} Star;

typedef struct Asteroid {
    Vector2 position;
    float radius;
    float speed;
    bool active;
} Asteroid;

typedef struct Particle {
    Vector2 position;
    Vector2 velocity;
    float life;
    bool active;
} Particle;

void InitAsteroid(Asteroid *a, int level) {
    a->position = (Vector2){ rand() % SCREEN_WIDTH, -(rand() % SCREEN_HEIGHT) };
    a->radius = ASTEROID_RADIUS_MIN + (rand() % (ASTEROID_RADIUS_MAX - ASTEROID_RADIUS_MIN + 1)) + (level * 0.3f);
    if (a->radius > ASTEROID_RADIUS_MAX) a->radius = ASTEROID_RADIUS_MAX;
    a->speed = ASTEROID_SPEED_BASE + ASTEROID_SPEED_INCREMENT * level + (rand() % 3);
    if (a->speed > MAX_ASTEROID_SPEED) a->speed = MAX_ASTEROID_SPEED;
    a->active = true;
}

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "TEAM 5: Asteroid Dodger ");
    InitAudioDevice();
    SetTargetFPS(60);
    srand(time(NULL));

    // Sounds
    Sound explosionSound = LoadSound("explosion2.mp3");
    Music bgMusic = LoadMusicStream("starry_night.mp3");
    PlayMusicStream(bgMusic);

    // Player
    Vector2 playerPos = { SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };

    // Stars
    Star stars[MAX_STARS];
    for (int i = 0; i < MAX_STARS; i++) {
        stars[i].position = (Vector2){ rand() % SCREEN_WIDTH, rand() % SCREEN_HEIGHT };
        stars[i].speed = 1 + rand() % 3;
    }

    // Asteroids
    Asteroid asteroids[MAX_ASTEROIDS] = { 0 };
    int asteroidCount = 20;
    for (int i = 0; i < asteroidCount; i++) {
        InitAsteroid(&asteroids[i], 1);
    }

    // Particles
    Particle particles[MAX_PARTICLES] = { 0 };

    bool gameOver = false;
    bool paused = false;
    int score = 0;
    int level = 1;
    float timeAccumulator = 0;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        UpdateMusicStream(bgMusic);

        if (IsKeyPressed(KEY_P)) paused = !paused;

        if (!paused)
        {
            if (!gameOver) {
                // Player input
                if (IsKeyDown(KEY_LEFT)) playerPos.x -= PLAYER_SPEED;
                if (IsKeyDown(KEY_RIGHT)) playerPos.x += PLAYER_SPEED;
                if (IsKeyDown(KEY_UP)) playerPos.y -= PLAYER_SPEED;
                if (IsKeyDown(KEY_DOWN)) playerPos.y += PLAYER_SPEED;

                // Clamp player inside screen
                if (playerPos.x < PLAYER_RADIUS) playerPos.x = PLAYER_RADIUS;
                if (playerPos.x > SCREEN_WIDTH - PLAYER_RADIUS) playerPos.x = SCREEN_WIDTH - PLAYER_RADIUS;
                if (playerPos.y < PLAYER_RADIUS) playerPos.y = PLAYER_RADIUS;
                if (playerPos.y > SCREEN_HEIGHT - PLAYER_RADIUS) playerPos.y = SCREEN_HEIGHT - PLAYER_RADIUS;

                // Move stars smoothly with horizontal randomness on reset
                for (int i = 0; i < MAX_STARS; i++) {
                    stars[i].position.y += stars[i].speed;
                    if (stars[i].position.y > SCREEN_HEIGHT) {
                        stars[i].position.y = 0;
                        stars[i].position.x = rand() % SCREEN_WIDTH;
                    }
                }

                // Move asteroids & check collision
                for (int i = 0; i < asteroidCount; i++) {
                    if (!asteroids[i].active) continue;

                    asteroids[i].position.y += asteroids[i].speed;
                    if (asteroids[i].position.y > SCREEN_HEIGHT) {
                        asteroids[i].position.y = -rand() % SCREEN_HEIGHT;
                        asteroids[i].position.x = rand() % SCREEN_WIDTH;
                    }

                    float dx = asteroids[i].position.x - playerPos.x;
                    float dy = asteroids[i].position.y - playerPos.y;
                    float dist = sqrtf(dx * dx + dy * dy);

                    if (dist < asteroids[i].radius + PLAYER_RADIUS) {
                        gameOver = true;
                        PlaySound(explosionSound);

                        // Initialize particles on explosion
                        for (int p = 0; p < MAX_PARTICLES; p++) {
                            particles[p].active = true;
                            particles[p].position = playerPos;
                            float angle = ((float)(rand() % 360)) * PI / 180.0f;
                            float speed = PARTICLE_MIN_SPEED + (float)(rand() % ((int)((PARTICLE_MAX_SPEED - PARTICLE_MIN_SPEED) * 10))) / 10.0f;
                            particles[p].velocity = (Vector2){ cosf(angle) * speed, sinf(angle) * speed };
                            particles[p].life = PARTICLE_LIFE;
                        }
                    }
                }

                // Score + Level logic
                timeAccumulator += dt;
                if (timeAccumulator >= 0.1f) {
                    score++;
                    timeAccumulator = 0;

                    if (score % LEVEL_UP_SCORE == 0 && level < MAX_LEVEL) {
                        level++;

                        for (int i = 0; i < asteroidCount; i++) {
                            asteroids[i].speed += ASTEROID_SPEED_INCREMENT;
                            if (asteroids[i].speed > MAX_ASTEROID_SPEED) asteroids[i].speed = MAX_ASTEROID_SPEED;

                            asteroids[i].radius += 0.5f;
                            if (asteroids[i].radius > ASTEROID_RADIUS_MAX) asteroids[i].radius = ASTEROID_RADIUS_MAX;
                        }

                        for (int i = 0; i < ASTEROIDS_PER_LEVEL && asteroidCount < MAX_ASTEROIDS; i++, asteroidCount++) {
                            InitAsteroid(&asteroids[asteroidCount], level);
                        }
                    }
                }
            }
            else {
                // Update particles with gravity and fade out
                for (int p = 0; p < MAX_PARTICLES; p++) {
                    if (particles[p].active && particles[p].life > 0) {
                        particles[p].velocity.y += PARTICLE_GRAVITY;

                        particles[p].position.x += particles[p].velocity.x;
                        particles[p].position.y += particles[p].velocity.y;
                        particles[p].life -= dt * 1.5f;

                        if (particles[p].life <= 0) {
                            particles[p].active = false;
                        }
                    }
                }

                if (IsKeyPressed(KEY_R)) {
                    playerPos = (Vector2){ SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };
                    gameOver = false;
                    score = 0;
                    level = 1;
                    asteroidCount = 20;
                    timeAccumulator = 0;

                    for (int i = 0; i < asteroidCount; i++) {
                        InitAsteroid(&asteroids[i], level);
                    }
                }
            }
        }

        // DRAWING
        BeginDrawing();
        ClearBackground(BLACK);

        for (int i = 0; i < MAX_STARS; i++) {
            DrawPixelV(stars[i].position, WHITE);
        }

        for (int i = 0; i < asteroidCount; i++) {
            if (asteroids[i].active)
                DrawCircleV(asteroids[i].position, asteroids[i].radius, GRAY);
        }

        if (!gameOver) {
            Vector2 nose = { playerPos.x, playerPos.y - 20 };
            Vector2 leftWing = { playerPos.x - 15, playerPos.y + 20 };
            Vector2 rightWing = { playerPos.x + 15, playerPos.y + 20 };

            DrawTriangle(nose, leftWing, rightWing, LIGHTGRAY);
            DrawRectangleV((Vector2){ playerPos.x - 20, playerPos.y + 10 }, (Vector2){ 10, 20 }, DARKGRAY);
            DrawRectangleV((Vector2){ playerPos.x + 10, playerPos.y + 10 }, (Vector2){ 10, 20 }, DARKGRAY);
        }
        else {
            for (int p = 0; p < MAX_PARTICLES; p++) {
                if (particles[p].active && particles[p].life > 0) {
                    Color c = (Color){
                        255,
                        (unsigned char)(255 * (particles[p].life / PARTICLE_LIFE)),
                        (unsigned char)(255 * (particles[p].life / PARTICLE_LIFE)),
                        (unsigned char)(255 * (particles[p].life / PARTICLE_LIFE))
                    };
                    DrawCircleV(particles[p].position, PARTICLE_SIZE, c);
                }
            }
        }

        DrawText(TextFormat("Score: %d", score), 10, 10, 20, YELLOW);
        DrawText(TextFormat("Level: %d", level), 10, 40, 20, ORANGE);

        if (gameOver) {
            DrawText("GAME OVER!", SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT / 2 - 20, 40, RED);
            DrawText("Press R to restart", SCREEN_WIDTH / 2 - 90, SCREEN_HEIGHT / 2 + 30, 20, WHITE);
        }

        if (paused) {
            DrawText("PAUSED", SCREEN_WIDTH / 2 - 50, SCREEN_HEIGHT / 2 - 20, 40, WHITE);
        }

        EndDrawing();
    }

    UnloadSound(explosionSound);
    UnloadMusicStream(bgMusic);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}
