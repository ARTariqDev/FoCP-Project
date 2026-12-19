#include "decor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>

using namespace std;

const Color BLOOD_TINT = {210, 175, 175, 255};
const Color BONES_TINT = {205, 195, 180, 255};
const Color PUDDLE_COLOR = {14, 18, 28, 255};
const Color PUDDLE_GLINT = {58, 72, 92, 255};
const Color CRACK_COLOR = {8, 7, 12, 140};
const Color COBWEB_TINT = {190, 195, 205, 145};
const Color CHAIN_TINT = {195, 190, 200, 215};
const Color TORCH_GLOW_COLOR = {255, 145, 48, 58};

static float rand01() {
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(nullptr));
        seeded = true;
    }
    return (float)rand() / (float)RAND_MAX;
}

static bool inView(int row, int col, const ViewBounds& view, int pad = 0) {
    return row >= view.startRow - pad && row <= view.endRow + pad &&
           col >= view.startCol - pad && col <= view.endCol + pad;
}

// =============================================================================
// Decor generation
// =============================================================================

static void placeWallProps(const Maze& maze, MazeDecor& decor) {
    int rows = maze.getRows();
    int cols = maze.getCols();

    vector<GridPos> northWalls;
    for (int row = 0; row < rows - 1; row++) {
        for (int col = 1; col < cols - 1; col++) {
            bool isWallAboveFloor =
                maze.at(row, col) == Cell::WALL && maze.at(row + 1, col) == Cell::FLOOR;
            if (isWallAboveFloor) {
                northWalls.push_back({row, col});
            }
        }
    }

    for (int i = (int)northWalls.size() - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        swap(northWalls[i], northWalls[j]);
    }

    for (GridPos wall : northWalls) {
        bool nearTorch = false;
        for (const TorchProp& torch : decor.torches) {
            int manhattan = abs(wall.row - torch.row) + abs(wall.col - torch.col);
            if (manhattan < TORCH_MIN_SPACING) {
                nearTorch = true;
                break;
            }
        }

        if (!nearTorch && rand01() < TORCH_CHANCE) {
            decor.torches.push_back({wall.row, wall.col, rand01() * 10.0f});
        } else if (rand01() < CHAIN_CHANCE) {
            decor.chains.push_back(wall);
        }
    }
}

static void placeFloorDecal(MazeDecor& decor, int row, int col, int wallCount) {
    bool isDeadEnd = (wallCount >= 3);
    float bloodChance = isDeadEnd ? BLOOD_CHANCE_DEAD_END : BLOOD_CHANCE_NORMAL;
    float bonesChance = isDeadEnd ? BONES_CHANCE_DEAD_END : BONES_CHANCE_NORMAL;
    float roll = rand01();

    FloorDecal decal;
    decal.row = row;
    decal.col = col;

    if (roll < bloodChance) {
        decal.kind = FloorDecalKind::BLOOD;
        decal.rotation = (float)((int)(rand01() * 4) * 90);
        decal.scale = 0.54f + rand01() * 0.34f;
        decal.offsetX = (rand01() - 0.5f) * 14.0f;
        decal.offsetY = (rand01() - 0.5f) * 14.0f;
        decal.alpha = (unsigned char)(175 + rand01() * 55);
        decal.flipX = (rand01() < 0.5f);
        decor.floorDecals.push_back(decal);
    } else if (roll < bloodChance + bonesChance) {
        decal.kind = FloorDecalKind::BONES;
        decal.scale = 0.48f + rand01() * 0.20f;
        decal.offsetX = (rand01() - 0.5f) * 14.0f;
        decal.offsetY = (rand01() - 0.5f) * 12.0f;
        decal.alpha = (unsigned char)(215 + rand01() * 35);
        decal.flipX = (rand01() < 0.5f);
        decor.floorDecals.push_back(decal);
    } else if (roll < bloodChance + bonesChance + PUDDLE_CHANCE) {
        decal.kind = FloorDecalKind::PUDDLE;
        decal.scale = 0.45f + rand01() * 0.35f;
        decal.offsetX = (rand01() - 0.5f) * 16.0f;
        decal.offsetY = (rand01() - 0.5f) * 16.0f;
        decal.alpha = (unsigned char)(85 + rand01() * 45);
        decor.floorDecals.push_back(decal);
    } else if (roll < bloodChance + bonesChance + PUDDLE_CHANCE + CRACK_CHANCE) {
        decal.kind = FloorDecalKind::CRACK;
        decal.rotation = (float)((int)(rand01() * 4) * 90);
        decal.scale = 0.6f + rand01() * 0.3f;
        decal.offsetX = (rand01() - 0.5f) * 12.0f;
        decal.offsetY = (rand01() - 0.5f) * 12.0f;
        decal.alpha = CRACK_COLOR.a;
        decor.floorDecals.push_back(decal);
    }
}

MazeDecor generateMazeDecor(const Maze& maze) {
    MazeDecor decor;
    placeWallProps(maze, decor);

    int rows = maze.getRows();
    int cols = maze.getCols();
    GridPos start = maze.getStart();
    GridPos monsterSpawn = maze.getMonsterSpawn();

    for (int row = 1; row < rows - 1; row++) {
        for (int col = 1; col < cols - 1; col++) {
            if (maze.at(row, col) != Cell::FLOOR) continue;

            bool wallN = (maze.at(row - 1, col) == Cell::WALL);
            bool wallS = (maze.at(row + 1, col) == Cell::WALL);
            bool wallW = (maze.at(row, col - 1) == Cell::WALL);
            bool wallE = (maze.at(row, col + 1) == Cell::WALL);
            int wallCount = (int)wallN + (int)wallS + (int)wallW + (int)wallE;

            // Corner cobwebs (0=TL, 1=TR, 2=BR, 3=BL)
            if (wallN && wallW && rand01() < COBWEB_CHANCE) decor.cobwebs.push_back({row, col, 0});
            if (wallN && wallE && rand01() < COBWEB_CHANCE) decor.cobwebs.push_back({row, col, 1});
            if (wallS && wallE && rand01() < COBWEB_CHANCE) decor.cobwebs.push_back({row, col, 2});
            if (wallS && wallW && rand01() < COBWEB_CHANCE) decor.cobwebs.push_back({row, col, 3});

            GridPos pos = {row, col};
            if (pos != start && pos != monsterSpawn) {
                placeFloorDecal(decor, row, col, wallCount);
            }
        }
    }

    return decor;
}

// =============================================================================
// Decor rendering
// =============================================================================

static void drawFloorDecal(const FloorDecal& decal, const MazeTextures& textures) {
    Vector2 center = cellCenter({decal.row, decal.col});
    center.x += decal.offsetX;
    center.y += decal.offsetY;

    if (decal.kind == FloorDecalKind::BLOOD || decal.kind == FloorDecalKind::BONES) {
        bool isBlood = (decal.kind == FloorDecalKind::BLOOD);
        const Texture2D& tex = isBlood ? textures.bloodStain : textures.bones;
        Color tint = isBlood ? BLOOD_TINT : BONES_TINT;
        tint.a = decal.alpha;

        float size = TILE_SIZE * decal.scale;
        float srcW = decal.flipX ? -(float)tex.width : (float)tex.width;
        Rectangle src = {0, 0, srcW, (float)tex.height};
        Rectangle dst = {center.x, center.y, size, size};
        DrawTexturePro(tex, src, dst, {size * 0.5f, size * 0.5f}, decal.rotation, tint);
    } else if (decal.kind == FloorDecalKind::PUDDLE) {
        float rx = 14.0f * decal.scale;
        float ry = 9.0f * decal.scale;
        Color mainCol = PUDDLE_COLOR;
        mainCol.a = decal.alpha;
        Color glintCol = PUDDLE_GLINT;
        glintCol.a = (unsigned char)(decal.alpha / 2);

        DrawEllipse((int)center.x, (int)center.y, rx, ry, mainCol);
        DrawEllipse((int)(center.x - rx * 0.25f), (int)(center.y - ry * 0.2f),
                    rx * 0.35f, ry * 0.25f, glintCol);
    } else if (decal.kind == FloorDecalKind::CRACK) {
        float len = 14.0f * decal.scale;
        Color col = CRACK_COLOR;
        col.a = decal.alpha;

        Vector2 mid = {center.x - len * 0.1f, center.y + len * 0.2f};
        DrawLineEx({center.x - len, center.y - len * 0.4f}, mid, 2.0f, col);
        DrawLineEx(mid, {center.x + len * 0.8f, center.y - len * 0.2f}, 1.8f, col);
        DrawLineEx(mid, {center.x + len * 0.3f, center.y + len * 0.8f}, 1.5f, col);
    }
}

static void drawCobweb(const CobwebProp& web, const Texture2D& cobwebTex) {
    float size = TILE_SIZE * COBWEB_SCALE;
    float tileX = web.col * TILE_SIZE;
    float tileY = web.row * TILE_SIZE;
    float srcW = (float)cobwebTex.width;
    float srcH = (float)cobwebTex.height;

    Rectangle src = {0, 0, srcW, srcH};
    Rectangle dst = {tileX, tileY, size, size};

    if (web.corner == 1) {
        src.width = -srcW;
        dst.x = tileX + TILE_SIZE - size;
    } else if (web.corner == 2) {
        src.width = -srcW;
        src.height = -srcH;
        dst.x = tileX + TILE_SIZE - size;
        dst.y = tileY + TILE_SIZE - size;
    } else if (web.corner == 3) {
        src.height = -srcH;
        dst.y = tileY + TILE_SIZE - size;
    }

    DrawTexturePro(cobwebTex, src, dst, {0, 0}, 0.0f, COBWEB_TINT);
}

static void drawTorch(const TorchProp& torch, const Texture2D& torchSheet, float timeSec) {
    float flicker = 0.90f + 0.10f * sinf(timeSec * 12.0f + torch.phase) + 0.05f * cosf(timeSec * 21.0f + torch.phase * 1.7f);

    Vector2 wallCenter = cellCenter({torch.row, torch.col});
    Vector2 lightPos = {wallCenter.x, wallCenter.y + TILE_SIZE * 0.45f};
    Color glow = TORCH_GLOW_COLOR;
    glow.a = (unsigned char)(TORCH_GLOW_COLOR.a * flicker);

    drawCircleGradientCompat(lightPos, TILE_SIZE * TORCH_LIGHT_RADIUS_TILES * flicker, glow, BLANK);

    int frame = (int)(timeSec * TORCH_FPS + torch.phase) % TORCH_FRAMES;
    float frameW = (float)torchSheet.width / TORCH_FRAMES;
    float frameH = (float)torchSheet.height;
    float drawSize = TILE_SIZE * TORCH_SCALE;
    Rectangle src = {frame * frameW, 0.0f, frameW, frameH};
    Rectangle dst = {
        wallCenter.x - drawSize * 0.5f,
        wallCenter.y - drawSize * 0.45f,
        drawSize,
        drawSize
    };
    DrawTexturePro(torchSheet, src, dst, {0, 0}, 0.0f, WHITE);
}

void drawMazeDecor(const MazeDecor& decor, const MazeTextures& textures,
                   const ViewBounds& view, float timeSec) {
    for (const FloorDecal& decal : decor.floorDecals) {
        if (inView(decal.row, decal.col, view)) {
            drawFloorDecal(decal, textures);
        }
    }

    for (const CobwebProp& web : decor.cobwebs) {
        if (inView(web.row, web.col, view)) {
            drawCobweb(web, textures.cobweb);
        }
    }

    for (GridPos chain : decor.chains) {
        if (inView(chain.row, chain.col, view)) {
            drawTile(textures.chains, chain.row, chain.col, CHAIN_TINT, CHAIN_SCALE);
        }
    }

    for (const TorchProp& torch : decor.torches) {
        if (inView(torch.row, torch.col, view, 2)) {
            drawTorch(torch, textures.torchSheet, timeSec);
        }
    }
}
