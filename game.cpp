#include "raylib.h"
#include "pieceConfigs.h"
#include <array>
#include <vector>
#include <iostream>
#include <random>

constexpr int CELL_SIZE = 30;
constexpr int GRID_COLS = 10;
constexpr int GRID_ROWS = 20;
constexpr int SCREEN_WIDTH = GRID_COLS * CELL_SIZE;
constexpr int SCREEN_HEIGHT = GRID_ROWS * CELL_SIZE;

using ColorGrid = std::vector<std::vector<Color>>;

void drawGridLines();
void drawGrid(const ColorGrid& grid);
void drawActivePiece(const piece_configs::Piece& piece);
piece_configs::Piece createPiece(std::vector<char>& bag, const std::vector<char>& types);
bool isValidPosition(const piece_configs::Piece& piece, int testX, int testY, int testRotation, const ColorGrid& lock_grid);
void stampPieceToGrid(ColorGrid& lock_grid, const piece_configs::Piece& piece);
bool isLockedAboveTop(const piece_configs::Piece& piece);
void checkClears(ColorGrid& grid, int& linesCleared, int& score);
void lockAndSpawnPiece(
    piece_configs::Piece& activePiece,
    ColorGrid& lock_grid,
    std::vector<char>& bag,
    const std::vector<char>& types,
    bool& gameOver,
    int& linesCleared,
    int& score
);

int main() {
    const std::vector<char> types = {'i', 'o', 't', 's', 'z', 'j', 'l'};
    std::vector<char> bag = {'i', 'o', 't', 's', 'z', 'j', 'l'};
    ColorGrid lock_grid(GRID_ROWS, std::vector<Color>(GRID_COLS, BLANK));
    bool gameOver = false;

    int linesCleared = 0;
    int score = 0;

    piece_configs::Piece activePiece = createPiece(bag, types);
    if (!isValidPosition(activePiece, activePiece.x, activePiece.y, activePiece.rotation, lock_grid)) {
        gameOver = true;
    }

    const char* appDir = GetApplicationDirectory();
    ChangeDirectory(TextFormat("%s../Resources", appDir));

    SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    InitWindow(SCREEN_WIDTH + 200, SCREEN_HEIGHT, "tetris");
    SetTargetFPS(60);

    Font titleFont = LoadFontEx("tiny5duo.ttf", 48, 0, 250);
    Font scoreFont = LoadFontEx("PressStart2P-Regular.ttf", 24, 0, 250);
    Font labelFont = LoadFontEx("Silkscreen-Regular.ttf", 16, 0, 250);

    SetTextureFilter(titleFont.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(scoreFont.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(labelFont.texture, TEXTURE_FILTER_POINT);

    float timer = 0.0f;
    float normalInterval = 0.5f;
    float softDropInterval = 0.05f;

    float lockTimer = 0.0f;
    constexpr float LOCK_DELAY = 0.5f;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        timer += dt;

        if (!gameOver) {
            if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_UP)) {
                int nextRot = (activePiece.rotation + 1) % 4;
                if (isValidPosition(activePiece, activePiece.x, activePiece.y, nextRot, lock_grid)) {
                    activePiece.rotation = nextRot;
                }
            }

            if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_DOWN)) {
                int nextRot = (activePiece.rotation + 3) % 4;
                if (isValidPosition(activePiece, activePiece.x, activePiece.y, nextRot, lock_grid)) {
                    activePiece.rotation = nextRot;
                }
            }

            if (IsKeyPressed(KEY_A)) {
                if (isValidPosition(activePiece, activePiece.x - CELL_SIZE, activePiece.y, activePiece.rotation, lock_grid)) {
                    activePiece.x -= CELL_SIZE;
                }
            }

            if (IsKeyPressed(KEY_D)) {
                if (isValidPosition(activePiece, activePiece.x + CELL_SIZE, activePiece.y, activePiece.rotation, lock_grid)) {
                    activePiece.x += CELL_SIZE;
                }
            }

            if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W)) {
                while (isValidPosition(activePiece, activePiece.x, activePiece.y + CELL_SIZE, activePiece.rotation, lock_grid)) {
                    activePiece.y += CELL_SIZE;
                }
                lockAndSpawnPiece(activePiece, lock_grid, bag, types, gameOver, linesCleared, score);
                lockTimer = 0.0f;
                timer = 0.0f;
            }
        }

        if (!gameOver) {
            bool holdingSoftDrop = IsKeyDown(KEY_S);
            float activeInterval = holdingSoftDrop ? softDropInterval : normalInterval;

            if (timer >= activeInterval) {
                timer = 0.0f;

                if (isValidPosition(activePiece, activePiece.x, activePiece.y + CELL_SIZE, activePiece.rotation, lock_grid)) {
                    activePiece.y += CELL_SIZE;
                    lockTimer = 0.0f;
                }
            }

            bool canMoveDown = isValidPosition(activePiece, activePiece.x, activePiece.y + CELL_SIZE, activePiece.rotation, lock_grid);
            if (!canMoveDown) {
                lockTimer += dt;
                if (lockTimer >= LOCK_DELAY) {
                    lockAndSpawnPiece(activePiece, lock_grid, bag, types, gameOver, linesCleared, score);
                    lockTimer = 0.0f;
                    timer = 0.0f;
                }
            } else {
                lockTimer = 0.0f;
            }
        }

        BeginDrawing();
            ClearBackground(BLACK);
            drawGridLines();
            drawGrid(lock_grid);
            if (!gameOver) {
                drawActivePiece(activePiece);
                DrawTextEx(titleFont, "TETRIS", (Vector2){ SCREEN_WIDTH+15, 30 }, 48.0f, 2.0f, SKYBLUE);
                DrawTextEx(labelFont, "LINES CLEARED", (Vector2){ SCREEN_WIDTH+20, 100 }, 16.0f, 1.0f, LIGHTGRAY);
                DrawTextEx(scoreFont, TextFormat("%i", linesCleared), (Vector2){ SCREEN_WIDTH+25, 125 }, 24.0f, 2.0f, WHITE);
                DrawTextEx(labelFont, "SCORE", (Vector2){ SCREEN_WIDTH+20, 175 }, 16.0f, 1.0f, LIGHTGRAY);
                DrawTextEx(scoreFont, TextFormat("%i", score), (Vector2){ SCREEN_WIDTH+25, 200 }, 24.0f, 2.0f, WHITE);
            }
            if (gameOver) {
                DrawText("GAME OVER", 65, 270, 30, RED);
            }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}

void lockAndSpawnPiece(
    piece_configs::Piece& activePiece,
    ColorGrid& lock_grid,
    std::vector<char>& bag,
    const std::vector<char>& types,
    bool& gameOver,
    int& linesCleared,
    int& score
) {
    stampPieceToGrid(lock_grid, activePiece);

    if (isLockedAboveTop(activePiece)) {
        gameOver = true;
        return;
    }

    score += 25;
    checkClears(lock_grid, linesCleared, score);

    activePiece = createPiece(bag, types);
    if (!isValidPosition(activePiece, activePiece.x, activePiece.y, activePiece.rotation, lock_grid)) {
        gameOver = true;
    }
}

void drawGrid(const ColorGrid& grid) {
    int rows = static_cast<int>(grid.size());
    for (int row = 0; row < rows; ++row) {
        int cols = static_cast<int>(grid[row].size());
        for (int col = 0; col < cols; ++col) {
            if (grid[row][col].a != 0) {
                DrawRectangle(
                    col * CELL_SIZE,
                    row * CELL_SIZE,
                    CELL_SIZE,
                    CELL_SIZE,
                    grid[row][col]
                );
            }
        }
    }
}

void drawActivePiece(const piece_configs::Piece& piece) {
    const auto& shape = piece.positions[piece.rotation];
    int size = static_cast<int>(shape.size());

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            if (shape[row][col] == 1) {
                DrawRectangle(
                    piece.x + (col * CELL_SIZE),
                    piece.y + (row * CELL_SIZE),
                    CELL_SIZE,
                    CELL_SIZE,
                    piece.color
                );
            }
        }
    }
}

void checkClears(ColorGrid& grid, int& linesCleared, int& score) {
    if (grid.empty()) return;
    int cols = static_cast<int>(grid[0].size());
    std::vector<Color> emptyRow(cols, BLANK);
    std::vector<int> clearableRows;

    for (int row = 0; row < static_cast<int>(grid.size()); ++row) {
        bool full = true;
        for (int col = 0; col < cols; ++col) {
            if (grid[row][col].a == 0) {
                full = false;
                break;
            }
        }
        if (full) {
            clearableRows.push_back(row);
        }
    }

    for (int i = static_cast<int>(clearableRows.size()) - 1; i >= 0; --i) {
        grid.erase(grid.begin() + clearableRows[i]);
    }
    grid.insert(grid.begin(), clearableRows.size(), emptyRow);
    linesCleared += clearableRows.size();
    score += clearableRows.size() * 100;
}

bool isLockedAboveTop(const piece_configs::Piece& piece) {
    const auto& shape = piece.positions[piece.rotation];
    int size = static_cast<int>(shape.size());
    int baseRow = piece.y / CELL_SIZE;

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            if (shape[row][col] == 1 && (baseRow + row) < 0) {
                return true;
            }
        }
    }
    return false;
}

bool isValidPosition(const piece_configs::Piece& piece, int testX, int testY, int testRotation, const ColorGrid& lock_grid) {
    const auto& shape = piece.positions[testRotation];
    int gridSize = static_cast<int>(shape.size());

    for (int row = 0; row < gridSize; ++row) {
        for (int col = 0; col < gridSize; ++col) {
            if (shape[row][col] == 1) {
                int blockX = testX + (col * CELL_SIZE);
                int blockY = testY + (row * CELL_SIZE);

                if (blockX < 0 || blockX >= SCREEN_WIDTH || blockY >= SCREEN_HEIGHT) {
                    return false;
                }

                int gridCol = blockX / CELL_SIZE;
                int gridRow = blockY / CELL_SIZE;
                if (gridRow >= 0 && gridRow < GRID_ROWS && gridCol >= 0 && gridCol < GRID_COLS) {
                    if (lock_grid[gridRow][gridCol].a != 0) {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

void stampPieceToGrid(ColorGrid& lock_grid, const piece_configs::Piece& piece) {
    int targetX = piece.x/CELL_SIZE;
    int targetY = piece.y/CELL_SIZE;
    const auto& shape = piece.positions[piece.rotation];

    for (int row = 0; row < static_cast<int>(shape.size()); ++row) {
        for (int col = 0; col < static_cast<int>(shape[row].size()); ++col) {
            if (shape[row][col] == 0) continue;
            if (targetX+col >= GRID_COLS || targetY+row >= GRID_ROWS || targetX+col < 0 || targetY+row < 0) continue;
            lock_grid[targetY+row][targetX+col] = piece.color;
        }
    }
}

void drawGridLines() {
    for (int col = 0; col < GRID_COLS; ++col) {
        DrawLine(col * CELL_SIZE, 0, col * CELL_SIZE, SCREEN_HEIGHT, Color{ 80, 80, 80, 130 });
    }

    for (int row = 0; row < GRID_ROWS; ++row) {
        DrawLine(0, row * CELL_SIZE, SCREEN_WIDTH, row * CELL_SIZE, Color{ 80, 80, 80, 130 });
    }
    DrawLine(SCREEN_WIDTH, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Color{ 80, 80, 80, 130 });
}

piece_configs::Piece createPiece(std::vector<char>& bag, const std::vector<char>& types) {
    if (bag.empty()) {
        bag = types;
    }

    static thread_local std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<std::size_t> dist(0, bag.size() - 1);
    std::size_t randomIndex = dist(gen);

    char randomType = bag[randomIndex];
    bag.erase(bag.begin() + randomIndex);

    return piece_configs::Piece{randomType};
}
