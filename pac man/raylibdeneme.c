#define _CRT_SECURE_NO_WARNINGS
#include "raylib.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include "raymath.h"

#define TILE_SIZE 28
#define MAP_WIDTH 25
#define MAP_HEIGHT 19
#define MAX_GHOSTS 3
#define MAX_NAME_LEN 16
#define MAX_QUEUE (MAP_WIDTH * MAP_HEIGHT)
#define POWER_PELLET_COUNT 6
#define MAX_LEADERBOARD 10

typedef enum {
    STATE_SPLASH, STATE_NAME_ENTRY, STATE_GAME,
    STATE_GAMEOVER, STATE_WIN, STATE_PAUSE
} GameState;

typedef enum { TILE_WALL = 1, TILE_PELLET = 2, TILE_EMPTY = 0, TILE_POWER = 3 } TileType;

typedef struct {
    Vector2 position;
    Vector2 direction;
    Vector2 desiredDirection;
    int lives;
    int score;
} Player;

typedef struct {
    Vector2 position;
    Vector2 direction;
    Color color;
    int aiType;
    int frightened;
    float frightenedTime;
    int respawning;
    float respawnTimer;
} Ghost;

typedef struct {
    char name[MAX_NAME_LEN + 1];
    int score;
} LeaderboardEntry;

// --- Global Deðiþkenler ---
int map[MAP_HEIGHT][MAP_WIDTH];
Player pacman;
Ghost ghosts[MAX_GHOSTS];
char playerName[MAX_NAME_LEN + 1] = "";
GameState gameState = STATE_SPLASH;
float splashTimer = 0.0f;
int pauseMusicPlaying = 0;

Texture2D texPacman;
Texture2D texGhosts[MAX_GHOSTS];
Texture2D texHeart;
Sound soundDeath;
Sound soundBegin;
Sound soundChomp;
Sound soundEatGhost;
Sound soundPause;
float pacmanRotation = 0.0f;

// Liderlik tablosu
LeaderboardEntry leaderboard[MAX_LEADERBOARD];
int leaderboardCount = 0;
int leaderboardShow = 0;

const Vector2 DIRS[4] = { {1,0}, {0,1}, {-1,0}, {0,-1} };

const int orig_map[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,1,2,2,2,1,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,2,1,2,2,1,2,1,2,1,2,1,2,2,1,2,1,1,1,2,1},
    {1,2,1,0,1,2,1,1,2,1,2,1,2,1,2,1,2,1,1,2,1,0,1,2,1},
    {1,2,1,0,1,2,1,0,2,2,2,2,2,2,2,2,2,0,1,2,1,0,1,2,1},
    {1,2,1,2,1,2,1,0,1,1,1,1,1,1,1,1,1,0,1,2,1,2,1,2,1},
    {1,2,1,2,1,2,2,2,2,2,1,2,2,2,1,2,2,2,2,2,1,2,1,2,1},
    {1,2,2,2,1,1,1,0,1,2,1,2,1,2,1,2,1,0,1,1,1,2,2,2,1},
    {1,1,1,2,2,2,1,0,1,2,2,2,1,2,2,2,1,0,1,2,2,2,1,1,1},
    {1,2,2,2,1,2,1,2,1,1,1,2,2,2,1,1,1,2,1,2,1,2,2,2,1},
    {1,2,1,1,1,2,1,2,2,2,1,1,1,1,1,2,2,2,1,2,1,1,1,2,1},
    {1,2,1,0,1,2,1,0,0,2,2,2,2,2,2,2,0,0,1,2,1,0,1,2,1},
    {1,2,1,0,1,2,1,0,1,1,1,1,1,1,1,1,1,0,1,2,1,0,1,2,1},
    {1,2,1,2,1,2,2,2,2,2,2,1,2,1,2,2,2,2,2,2,1,2,1,2,1},
    {1,2,1,2,1,1,1,1,1,1,2,1,2,1,2,1,1,1,1,1,1,2,1,2,1},
    {1,2,1,2,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,2,1,2,1},
    {1,2,2,2,1,1,1,1,2,1,1,1,1,1,1,1,2,1,1,1,1,2,2,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

#define GHOST_BOX_X ((MAP_WIDTH/2)-1)
#define GHOST_BOX_Y ((MAP_HEIGHT/2)-1)
#define GHOST_BOX_CENTER_X (GHOST_BOX_X + 1)
#define GHOST_BOX_CENTER_Y (GHOST_BOX_Y + 1)

// --- Liderlik Tablosu Fonksiyonlarý (Ýngilizce, küçük ve opak kutu) ---
void LoadLeaderboard() {
    leaderboardCount = 0;
    FILE* f = fopen("scores.dat", "rb");
    if (!f) return;
    fread(&leaderboardCount, sizeof(int), 1, f);
    if (leaderboardCount > MAX_LEADERBOARD) leaderboardCount = MAX_LEADERBOARD;
    fread(leaderboard, sizeof(LeaderboardEntry), leaderboardCount, f);
    fclose(f);
}
void SaveLeaderboard() {
    FILE* f = fopen("scores.dat", "wb");
    if (!f) return;
    fwrite(&leaderboardCount, sizeof(int), 1, f);
    fwrite(leaderboard, sizeof(LeaderboardEntry), leaderboardCount, f);
    fclose(f);
}
void InsertLeaderboard(const char* name, int score) {
    LeaderboardEntry newEntry;
    strncpy(newEntry.name, name, MAX_NAME_LEN); newEntry.name[MAX_NAME_LEN] = '\0';
    newEntry.score = score;
    LoadLeaderboard();
    leaderboard[leaderboardCount++] = newEntry;
    if (leaderboardCount > MAX_LEADERBOARD) leaderboardCount = MAX_LEADERBOARD;
    for (int i = 0; i < leaderboardCount - 1; i++) {
        for (int j = i + 1; j < leaderboardCount; j++) {
            if (leaderboard[j].score > leaderboard[i].score) {
                LeaderboardEntry tmp = leaderboard[i];
                leaderboard[i] = leaderboard[j];
                leaderboard[j] = tmp;
            }
        }
    }
    if (leaderboardCount > MAX_LEADERBOARD) leaderboardCount = MAX_LEADERBOARD;
    SaveLeaderboard();
}
void DrawLeaderboardPopup() {
    int w = 340, h = 170;
    int x = (GetScreenWidth() - w) / 2;
    int y = (GetScreenHeight() - h) / 2;
    BeginDrawing();
    ClearBackground(BLACK);
    DrawRectangle(x, y, w, h, BLACK);
    DrawRectangleLines(x, y, w, h, YELLOW);

    int titleFont = 32;
    const char* title = "LEADERBOARD";
    int titleWidth = MeasureText(title, titleFont);
    int titleX = x + (w - titleWidth) / 2;
    DrawText(title, titleX, y + 14, titleFont, YELLOW);

    for (int i = 0; i < 3 && i < leaderboardCount; i++) {
        const char* isim = leaderboard[i].name;
        int skor = leaderboard[i].score;
        char line[64];
        snprintf(line, sizeof(line), "%d. %s - %d", i + 1, isim, skor);
        DrawText(line, x + 30, y + 60 + i * 28, 24, WHITE);
    }
    if (leaderboardCount == 0) {
        DrawText("No scores yet.", x + 30, y + 62, 22, LIGHTGRAY);
    }
    DrawText("Press any key to close", x + 30, y + h - 30, 18, GRAY);
    EndDrawing();
}
void DrawLeaderboardMiniButton() {
    int w = 160, h = 38;
    int x = GetScreenWidth() - w - 18;
    int y = GetScreenHeight() - h - 18;
    Color bg = leaderboardShow ? Fade(YELLOW, 0.5f) : Fade(DARKBLUE, 0.7f);
    DrawRectangle(x, y, w, h, bg);
    DrawRectangleLines(x, y, w, h, YELLOW);
    DrawText("Leaderboard", x + 20, y + 8, 22, YELLOW);
}

// --- OYUN FONKSÝYONLARI ---
void GetPelletAndEmptyCoords(int coords[(MAP_WIDTH * MAP_HEIGHT)][2], int* count) {
    *count = 0;
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            if (orig_map[y][x] == TILE_PELLET || orig_map[y][x] == TILE_EMPTY) {
                coords[*count][0] = x;
                coords[*count][1] = y;
                (*count)++;
            }
        }
    }
}
void InitMapWithRandomPowerPellets(void) {
    for (int y = 0; y < MAP_HEIGHT; y++)
        for (int x = 0; x < MAP_WIDTH; x++)
            map[y][x] = orig_map[y][x];
    int coords[MAP_WIDTH * MAP_HEIGHT][2];
    int count = 0;
    GetPelletAndEmptyCoords(coords, &count);
    for (int i = count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tx = coords[i][0], ty = coords[i][1];
        coords[i][0] = coords[j][0]; coords[i][1] = coords[j][1];
        coords[j][0] = tx;           coords[j][1] = ty;
    }
    for (int i = 0; i < POWER_PELLET_COUNT; i++) {
        int x = coords[i][0], y = coords[i][1];
        map[y][x] = TILE_POWER;
    }
}
Color GetGhostColor(int index) {
    switch (index) {
    case 0: return RED;
    case 1: return SKYBLUE;
    case 2: return ORANGE;
    default: return WHITE;
    }
}
Color GetWallColor() { return DARKBLUE; }
Color GetPelletColor() { return WHITE; }
Color GetPowerPelletColor() { return GOLD; }
Color GetScoreColor() { return GREEN; }
Color GetPacmanColor() { return YELLOW; }
int CheckWallCollisionInt(int x, int y) {
    if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) return 1;
    return (map[y][x] == TILE_WALL);
}
void ResetGame(void) {
    InitMapWithRandomPowerPellets();
    pacman.position = (Vector2){ 1.0f, 1.0f };
    pacman.direction = (Vector2){ 1.0f, 0.0f };
    pacman.desiredDirection = pacman.direction;
    pacman.lives = 3;
    pacman.score = 0;
    ghosts[0].position = (Vector2){ MAP_WIDTH - 2.0f, 1.0f };
    ghosts[1].position = (Vector2){ 1.0f, MAP_HEIGHT - 2.0f };
    ghosts[2].position = (Vector2){ MAP_WIDTH - 2.0f, MAP_HEIGHT - 2.0f };
    for (int i = 0; i < MAX_GHOSTS; i++) {
        ghosts[i].direction = DIRS[rand() % 4];
        ghosts[i].color = GetGhostColor(i);
        ghosts[i].aiType = i;
        ghosts[i].frightened = 0;
        ghosts[i].frightenedTime = 0.0f;
        ghosts[i].respawning = 0;
        ghosts[i].respawnTimer = 0.0f;
    }
}
int FindBestDirection(int sx, int sy, int ex, int ey) {
    int visited[MAP_HEIGHT][MAP_WIDTH] = { 0 };
    int fromDir[MAP_HEIGHT][MAP_WIDTH] = { 0 };
    int qx[MAX_QUEUE], qy[MAX_QUEUE], qd[MAX_QUEUE];
    int front = 0, back = 0;
    int dx[4] = { 1,0,-1,0 };
    int dy[4] = { 0,1,0,-1 };
    qx[back] = sx; qy[back] = sy; qd[back] = -1; back++;
    visited[sy][sx] = 1;
    while (front < back) {
        int x = qx[front], y = qy[front], d = qd[front]; front++;
        if (x == ex && y == ey) {
            while (fromDir[y][x] != -1 && !(x == sx && y == sy)) {
                d = fromDir[y][x];
                x -= dx[d]; y -= dy[d];
            }
            return d;
        }
        for (int i = 0;i < 4;i++) {
            int nx = x + dx[i], ny = y + dy[i];
            if (nx >= 0 && nx < MAP_WIDTH && ny >= 0 && ny < MAP_HEIGHT &&
                !visited[ny][nx] && map[ny][nx] != TILE_WALL) {
                visited[ny][nx] = 1;
                fromDir[ny][nx] = i;
                qx[back] = nx; qy[back] = ny; qd[back] = i; back++;
            }
        }
    }
    return -1;
}
void GetGhostTarget(int idx, int* tx, int* ty) {
    int px = (int)(pacman.position.x + 0.5f);
    int py = (int)(pacman.position.y + 0.5f);
    switch (idx) {
    case 0: *tx = px; *ty = py; break;
    case 1: {
        int dx = (int)(pacman.direction.x * 4);
        int dy = (int)(pacman.direction.y * 4);
        *tx = px + dx;
        *ty = py + dy;
        if (*tx < 0) *tx = 0;
        if (*tx >= MAP_WIDTH) *tx = MAP_WIDTH - 1;
        if (*ty < 0) *ty = 0;
        if (*ty >= MAP_HEIGHT) *ty = MAP_HEIGHT - 1;
        if (map[*ty][*tx] == TILE_WALL) { *tx = px; *ty = py; }
        break;
    }
    case 2: {
        int bx = (int)(ghosts[0].position.x + 0.5f);
        int by = (int)(ghosts[0].position.y + 0.5f);
        *tx = (px + bx) / 2; *ty = (py + by) / 2; break;
    }
    default: *tx = px; *ty = py; break;
    }
}
int CanMove(Vector2 pos, Vector2 dir) {
    int nx = (int)(pos.x + dir.x + 0.5f);
    int ny = (int)(pos.y + dir.y + 0.5f);
    return !CheckWallCollisionInt(nx, ny);
}
Vector2 GetRandomOpenDirection(Vector2 pos) {
    int open[4]; int count = 0;
    for (int d = 0; d < 4; d++) {
        if (CanMove(pos, DIRS[d])) open[count++] = d;
    }
    if (count == 0) return (Vector2) { 0, 0 };
    int sel = rand() % count;
    return DIRS[open[sel]];
}
void UpdatePacman(float delta) {
    float speed = 8.0f * delta;
    if (IsKeyDown(KEY_UP)) pacman.desiredDirection = (Vector2){ 0,-1 };
    else if (IsKeyDown(KEY_DOWN)) pacman.desiredDirection = (Vector2){ 0,1 };
    else if (IsKeyDown(KEY_LEFT)) pacman.desiredDirection = (Vector2){ -1,0 };
    else if (IsKeyDown(KEY_RIGHT)) pacman.desiredDirection = (Vector2){ 1,0 };
    if (pacman.direction.x == 1 && pacman.direction.y == 0) pacmanRotation = 0.0f;
    else if (pacman.direction.x == 0 && pacman.direction.y == 1) pacmanRotation = 90.0f;
    else if (pacman.direction.x == -1 && pacman.direction.y == 0) pacmanRotation = 180.0f;
    else if (pacman.direction.x == 0 && pacman.direction.y == -1) pacmanRotation = 270.0f;
    float cx = roundf(pacman.position.x);
    float cy = roundf(pacman.position.y);
    if (fabsf(pacman.position.x - cx) < 0.18f && fabsf(pacman.position.y - cy) < 0.18f) {
        if (CanMove((Vector2) { cx, cy }, pacman.desiredDirection))
            pacman.direction = pacman.desiredDirection;
        if (!CanMove((Vector2) { cx, cy }, pacman.direction))
            pacman.direction = (Vector2){ 0,0 };
    }
    Vector2 nextPos = Vector2Add(pacman.position, Vector2Scale(pacman.direction, speed));
    int nx = (int)(nextPos.x + 0.5f);
    int ny = (int)(nextPos.y + 0.5f);
    if (!CheckWallCollisionInt(nx, ny)) pacman.position = nextPos;
    else {
        pacman.position.x = cx;
        pacman.position.y = cy;
    }
    int px = (int)(pacman.position.x + 0.5f);
    int py = (int)(pacman.position.y + 0.5f);
    static int lastPellet = 0;
    if ((map[py][px] == TILE_PELLET || map[py][px] == TILE_POWER) && !lastPellet) {
        PlaySound(soundChomp);
        lastPellet = 1;
    }
    if (map[py][px] == TILE_PELLET) {
        map[py][px] = TILE_EMPTY;
        pacman.score += 10;
    }
    else if (map[py][px] == TILE_POWER) {
        map[py][px] = TILE_EMPTY;
        pacman.score += 50;
        for (int i = 0; i < MAX_GHOSTS; i++) {
            ghosts[i].frightened = 1;
            ghosts[i].frightenedTime = 6.0f;
        }
    }
    if (map[py][px] != TILE_PELLET && map[py][px] != TILE_POWER) {
        lastPellet = 0;
    }
}
void UpdateGhosts(float delta) {
    float speedNormal = 6.0f * delta;
    float speedFright = 3.0f * delta;
    for (int i = 0; i < MAX_GHOSTS; i++) {
        if (ghosts[i].respawning) {
            ghosts[i].respawnTimer -= delta;
            ghosts[i].position.x = GHOST_BOX_CENTER_X;
            ghosts[i].position.y = GHOST_BOX_CENTER_Y;
            if (ghosts[i].respawnTimer <= 0.0f) {
                ghosts[i].direction = (Vector2){ 0, -1 };
                ghosts[i].respawning = 0;
            }
            continue;
        }
        if (ghosts[i].frightened) {
            ghosts[i].frightenedTime -= delta;
            if (ghosts[i].frightenedTime <= 0.0f) {
                ghosts[i].frightened = 0;
                ghosts[i].frightenedTime = 0.0f;
            }
        }
        int gx = (int)(ghosts[i].position.x + 0.5f);
        int gy = (int)(ghosts[i].position.y + 0.5f);
        int tx, ty;
        if (ghosts[i].frightened) {
            if (pacman.position.x < MAP_WIDTH / 2 && pacman.position.y < MAP_HEIGHT / 2) {
                tx = MAP_WIDTH - 2; ty = MAP_HEIGHT - 2;
            }
            else if (pacman.position.x >= MAP_WIDTH / 2 && pacman.position.y < MAP_HEIGHT / 2) {
                tx = 1; ty = MAP_HEIGHT - 2;
            }
            else if (pacman.position.x < MAP_WIDTH / 2 && pacman.position.y >= MAP_HEIGHT / 2) {
                tx = MAP_WIDTH - 2; ty = 1;
            }
            else {
                tx = 1; ty = 1;
            }
        }
        else {
            GetGhostTarget(i, &tx, &ty);
        }
        int dir = FindBestDirection(gx, gy, tx, ty);
        Vector2 move = ghosts[i].direction;
        if (fabsf(ghosts[i].position.x - gx) < 0.18f && fabsf(ghosts[i].position.y - gy) < 0.18f) {
            if (dir != -1) move = DIRS[dir];
            else move = GetRandomOpenDirection((Vector2) { gx, gy });
            if (!CanMove((Vector2) { gx, gy }, move)) move = GetRandomOpenDirection((Vector2) { gx, gy });
            ghosts[i].direction = move;
        }
        float speed = ghosts[i].frightened ? speedFright : speedNormal;
        Vector2 nextPos = Vector2Add(ghosts[i].position, Vector2Scale(ghosts[i].direction, speed));
        int nxx = (int)(nextPos.x + 0.5f);
        int nxy = (int)(nextPos.y + 0.5f);
        if (!CheckWallCollisionInt(nxx, nxy)) ghosts[i].position = nextPos;
        else {
            ghosts[i].position.x = gx;
            ghosts[i].position.y = gy;
        }
    }
}
int GetPelletCount(void) {
    int count = 0;
    for (int y = 0; y < MAP_HEIGHT; y++)
        for (int x = 0; x < MAP_WIDTH; x++)
            if (map[y][x] == TILE_PELLET || map[y][x] == TILE_POWER)
                count++;
    return count;
}
void UpdateGame(float delta) {
    UpdatePacman(delta);
    UpdateGhosts(delta);
    for (int i = 0; i < MAX_GHOSTS; i++) {
        if (ghosts[i].respawning) continue;
        if (Vector2Distance(pacman.position, ghosts[i].position) < 0.6f) {
            if (ghosts[i].frightened) {
                ghosts[i].position = (Vector2){ GHOST_BOX_CENTER_X, GHOST_BOX_CENTER_Y };
                ghosts[i].direction = (Vector2){ 0, 0 };
                ghosts[i].frightened = 0;
                ghosts[i].frightenedTime = 0.0f;
                ghosts[i].respawning = 1;
                ghosts[i].respawnTimer = 1.2f;
                pacman.score += 200;
                PlaySound(soundEatGhost);
            }
            else {
                pacman.lives--;
                PlaySound(soundDeath);
                pacman.position = (Vector2){ 1.0f, 1.0f };
                pacman.direction = (Vector2){ 1.0f, 0.0f };
                pacman.desiredDirection = pacman.direction;
                if (pacman.lives <= 0) { gameState = STATE_GAMEOVER; }
                break;
            }
        }
    }
    if (GetPelletCount() == 0) {
        gameState = STATE_WIN;
    }
}
void DrawHeartPNG(int x, int y, int size, Texture2D heartTex) {
    float scale = (float)size / (float)heartTex.width;
    Vector2 pos = { x - (heartTex.width * scale) / 2.0f, y - (heartTex.height * scale) / 2.0f };
    DrawTextureEx(heartTex, pos, 0.0f, scale, WHITE);
}
void DrawPauseScreen(void) {
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("PAUSED", GetScreenWidth() / 2 - MeasureText("PAUSED", 80) / 2, GetScreenHeight() / 2 - 60, 80, YELLOW);
    DrawText("Press P to Resume", GetScreenWidth() / 2 - MeasureText("Press P to Resume", 30) / 2, GetScreenHeight() / 2 + 40, 30, LIGHTGRAY);
    EndDrawing();
}
void DrawGame(void) {
    BeginDrawing();
    ClearBackground(BLACK);
    float scale = 0.5f;
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            int val = map[y][x];
            if (val == TILE_WALL)
                DrawRectangle(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE, GetWallColor());
            else if (val == TILE_PELLET)
                DrawCircle(x * TILE_SIZE + TILE_SIZE / 2, y * TILE_SIZE + TILE_SIZE / 2, 6, GetPelletColor());
            else if (val == TILE_POWER)
                DrawCircle(x * TILE_SIZE + TILE_SIZE / 2, y * TILE_SIZE + TILE_SIZE / 2, 10, GetPowerPelletColor());
        }
    }
    Vector2 pacmanPos = {
        pacman.position.x * TILE_SIZE + TILE_SIZE / 2,
        pacman.position.y * TILE_SIZE + TILE_SIZE / 2
    };
    Vector2 texOrigin = { (texPacman.width * scale) / 2.0f, (texPacman.height * scale) / 2.0f };
    DrawTexturePro(
        texPacman,
        (Rectangle) {
        0, 0, texPacman.width, texPacman.height
    },
        (Rectangle) {
        pacmanPos.x, pacmanPos.y, texPacman.width* scale, texPacman.height* scale
    },
        texOrigin, pacmanRotation, WHITE
    );
    for (int i = 0; i < MAX_GHOSTS; i++) {
        Vector2 ghostPos = {
            ghosts[i].position.x * TILE_SIZE + TILE_SIZE / 2 - (texGhosts[i].width * scale) / 2,
            ghosts[i].position.y * TILE_SIZE + TILE_SIZE / 2 - (texGhosts[i].height * scale) / 2
        };
        Color drawColor = ghosts[i].frightened ? BLUE : (ghosts[i].respawning ? GRAY : WHITE);
        DrawTextureEx(texGhosts[i], ghostPos, 0.0f, scale, drawColor);
    }
    DrawRectangle(0, 0, GetScreenWidth(), 38, Fade(DARKBLUE, 0.9f));
    DrawText(TextFormat("SCORE: %d", pacman.score), 12, 8, 22, GetScoreColor());
    DrawText(TextFormat("PLAYER: %s", playerName), 220, 8, 22, WHITE);
    int heartY = 21, heartX = GetScreenWidth() - 24;
    for (int i = 0; i < pacman.lives; i++) {
        DrawHeartPNG(heartX - i * 35, heartY, 32, texHeart);
    }
    EndDrawing();
}
void DrawSplash(void) {
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("PACMAN", GetScreenWidth() / 2 - MeasureText("PACMAN", 80) / 2, GetScreenHeight() / 2 - 60, 80, YELLOW);
    DrawText("Loading...", GetScreenWidth() / 2 - MeasureText("Loading...", 30) / 2, GetScreenHeight() / 2 + 40, 30, LIGHTGRAY);
    EndDrawing();
}
void DrawNameEntry(void) {
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("Enter your name:", GetScreenWidth() / 2 - MeasureText("Enter your name:", 30) / 2, GetScreenHeight() / 2 - 40, 30, YELLOW);
    int boxWidth = 400;
    int boxHeight = 50;
    int boxX = GetScreenWidth() / 2 - boxWidth / 2;
    int boxY = GetScreenHeight() / 2 + 10;
    DrawRectangle(boxX, boxY, boxWidth, boxHeight, DARKGRAY);
    DrawRectangleLines(boxX, boxY, boxWidth, boxHeight, YELLOW);
    DrawText(playerName, boxX + 10, boxY + 10, 30, WHITE);
    DrawText("Press Enter to Start", boxX, boxY + 60, 20, LIGHTGRAY);
    EndDrawing();
}
void DrawEndScreen(const char* text) {
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText(text, GetScreenWidth() / 2 - MeasureText(text, 80) / 2, GetScreenHeight() / 2 - 40, 80, YELLOW);
    DrawText(TextFormat("Score: %d", pacman.score), GetScreenWidth() / 2 - 120, GetScreenHeight() / 2 + 60, 40, WHITE);
    DrawText("Press [R] to Restart", GetScreenWidth() / 2 - 140, GetScreenHeight() / 2 + 120, 30, LIGHTGRAY);
    DrawText("Press [M] for Main Menu", GetScreenWidth() / 2 - 170, GetScreenHeight() / 2 + 170, 30, ORANGE);
    EndDrawing();
}

// --- MAIN ---
int main(void) {
    srand((unsigned int)time(NULL));
    int winWidth = MAP_WIDTH * TILE_SIZE;
    int winHeight = MAP_HEIGHT * TILE_SIZE;
    InitWindow(winWidth, winHeight, "Pacman");
    SetTargetFPS(60);

    InitAudioDevice();
    texPacman = LoadTexture("pacman.png");
    texGhosts[0] = LoadTexture("ghost_red.png");
    texGhosts[1] = LoadTexture("ghost_blue.png");
    texGhosts[2] = LoadTexture("ghost_orange.png");
    texHeart = LoadTexture("kalp.png");
    soundDeath = LoadSound("pacman_death.wav");
    soundBegin = LoadSound("pacman_beginning.wav");
    soundChomp = LoadSound("pacman_chomp.wav");
    soundEatGhost = LoadSound("pacman_eatghost.wav");
    soundPause = LoadSound("pacman_intermission.wav");

    ResetGame();
    gameState = STATE_SPLASH;
    splashTimer = 0.0f;
    pauseMusicPlaying = 0;
    PlaySound(soundBegin);

    static int addedScore = 0;

    while (!WindowShouldClose()) {
        float delta = GetFrameTime();

        if (gameState == STATE_GAME && IsKeyPressed(KEY_P)) {
            gameState = STATE_PAUSE;
            StopSound(soundBegin);
            if (!IsSoundPlaying(soundPause)) {
                PlaySound(soundPause);
                pauseMusicPlaying = 1;
            }
        }
        else if (gameState == STATE_PAUSE && IsKeyPressed(KEY_P)) {
            gameState = STATE_GAME;
            StopSound(soundPause);
            pauseMusicPlaying = 0;
        }

        if (leaderboardShow &&
            (IsKeyPressed(KEY_TAB) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_SPACE))) {
            leaderboardShow = 0;
        }

        if (leaderboardShow) {
            DrawLeaderboardPopup();
            continue;
        }

        if (gameState == STATE_SPLASH) {
            splashTimer += delta;
            if (splashTimer > 2.0f) gameState = STATE_NAME_ENTRY;
            DrawSplash();
        }
        else if (gameState == STATE_NAME_ENTRY) {
            int w = 160, h = 38;
            int x = GetScreenWidth() - w - 18;
            int y = GetScreenHeight() - h - 18;
            Vector2 mpos = GetMousePosition();
            int over = (mpos.x > x && mpos.x < x + w && mpos.y > y && mpos.y < y + h);

            if (!leaderboardShow && (IsKeyPressed(KEY_TAB) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && over)))
                leaderboardShow = 1;

            int key = GetCharPressed();
            while (key > 0) {
                if (((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z') ||
                    (key >= '0' && key <= '9') || key == '_') && strlen(playerName) < MAX_NAME_LEN) {
                    int len = strlen(playerName);
                    playerName[len] = (char)key;
                    playerName[len + 1] = '\0';
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE)) {
                int len = strlen(playerName);
                if (len > 0) playerName[len - 1] = '\0';
            }
            if (IsKeyPressed(KEY_ENTER) && strlen(playerName) > 0 && !leaderboardShow) {
                gameState = STATE_GAME;
                StopSound(soundPause);
                PlaySound(soundBegin);
            }
            DrawNameEntry();
            DrawLeaderboardMiniButton();
        }
        else if (gameState == STATE_PAUSE) {
            if (!IsSoundPlaying(soundPause)) {
                PlaySound(soundPause);
                pauseMusicPlaying = 1;
            }
            DrawPauseScreen();
        }
        else if (gameState == STATE_GAME) {
            UpdateGame(delta);
            DrawGame();
        }
        else if (gameState == STATE_GAMEOVER || gameState == STATE_WIN) {
            if (!addedScore) {
                InsertLeaderboard(playerName, pacman.score);
                addedScore = 1;
            }
            if (gameState == STATE_GAMEOVER) DrawEndScreen("GAME OVER");
            else DrawEndScreen("YOU WIN");
            if (IsKeyPressed(KEY_R)) {
                ResetGame();
                gameState = STATE_GAME;
                StopSound(soundPause);
                PlaySound(soundBegin);
                addedScore = 0;
            }
            // Ana menüye dönmek için M tuþu
            if (IsKeyPressed(KEY_M)) {
                ResetGame();
                strcpy(playerName, "");
                gameState = STATE_NAME_ENTRY;
                addedScore = 0;
            }
            if (IsKeyPressed(KEY_TAB) && !leaderboardShow)
                leaderboardShow = 1;
        }
    }

    UnloadTexture(texPacman);
    for (int i = 0; i < MAX_GHOSTS; i++) UnloadTexture(texGhosts[i]);
    UnloadTexture(texHeart);
    UnloadSound(soundDeath);
    UnloadSound(soundBegin);
    UnloadSound(soundChomp);
    UnloadSound(soundEatGhost);
    UnloadSound(soundPause);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}