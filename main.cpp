#include "raylib.h"
#include <vector>
#include <cstdlib>
#include <cstdint>
#include <algorithm>

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
#endif

// --- AYARLAR ---
const int GRID_WIDTH = 320;
const int GRID_HEIGHT = 240;
const int SCALE = 3;
const int SCREEN_WIDTH = GRID_WIDTH * SCALE;
const int SCREEN_HEIGHT = GRID_HEIGHT * SCALE;

const int CHUNK_SIZE = 16;
const int CHUNKS_X = GRID_WIDTH / CHUNK_SIZE;   // 20
const int CHUNKS_Y = GRID_HEIGHT / CHUNK_SIZE;  // 15

// --- ELEMENT TİPLERİ ---
enum ElementType : uint8_t {
    TYPE_EMPTY     = 0,
    TYPE_STONE     = 1,
    TYPE_SAND      = 2,
    TYPE_WATER     = 3,
    TYPE_ACID      = 4,
    TYPE_FIRE      = 5,
    TYPE_SMOKE     = 6,
    TYPE_WOOD      = 7,
    TYPE_GUNPOWDER = 8,
    TYPE_LAVA      = 9,
    TYPE_STEAM     = 10
};

// --- HÜCRE YAPISI ---
struct Particle {
    ElementType type;
    Color color;
    uint8_t life;
    bool has_updated;
};

// --- CHUNK YAPISI ---
struct Chunk {
    bool is_active;
    bool should_step;
};

// --- DÜNYA (WORLD) SINIFI ---
class World {
public:
    std::vector<Particle> grid;
    std::vector<Chunk> chunks;
    uint32_t pixel_buffer[GRID_WIDTH * GRID_HEIGHT];
    int active_chunk_count = 0;

    World() : grid(GRID_WIDTH * GRID_HEIGHT), chunks(CHUNKS_X * CHUNKS_Y) {
        clear();
    }

    void clear() {
        for (int i = 0; i < GRID_WIDTH * GRID_HEIGHT; ++i) {
            grid[i] = { TYPE_EMPTY, BLACK, 0, false };
            pixel_buffer[i] = 0xFF000000;
        }
        for (int i = 0; i < CHUNKS_X * CHUNKS_Y; ++i) {
            chunks[i] = { true, true };
        }
    }

    inline int get_index(int x, int y) const { return y * GRID_WIDTH + x; }
    inline bool is_valid(int x, int y) const { return x >= 0 && x < GRID_WIDTH && y >= 0 && y < GRID_HEIGHT; }
    inline int get_chunk_index(int cx, int cy) const { return cy * CHUNKS_X + cx; }

    void wake_chunk_at_pixel(int x, int y) {
        int cx = x / CHUNK_SIZE;
        int cy = y / CHUNK_SIZE;

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                int ncx = cx + dx;
                int ncy = cy + dy;
                if (ncx >= 0 && ncx < CHUNKS_X && ncy >= 0 && ncy < CHUNKS_Y) {
                    chunks[get_chunk_index(ncx, ncy)].should_step = true;
                }
            }
        }
    }

    void set_particle(int x, int y, ElementType type) {
        if (!is_valid(x, y)) return;
        int idx = get_index(x, y);

        Color c;
        uint8_t life = 0;
        int variation = (rand() % 30) - 15;

        switch (type) {
            case TYPE_STONE:
                c = (Color){ (unsigned char)std::clamp(120 + variation, 0, 255),
                             (unsigned char)std::clamp(120 + variation, 0, 255),
                             (unsigned char)std::clamp(120 + variation, 0, 255), 255 };
                break;
            case TYPE_SAND:
                c = (Color){ (unsigned char)std::clamp(230 + variation, 0, 255),
                             (unsigned char)std::clamp(195 + variation, 0, 255),
                             (unsigned char)std::clamp(100 + variation, 0, 255), 255 };
                break;
            case TYPE_WATER:
                c = (Color){ (unsigned char)std::clamp(40 + variation, 0, 255),
                             (unsigned char)std::clamp(120 + variation, 0, 255),
                             (unsigned char)std::clamp(230 + variation, 0, 255), 200 };
                break;
            case TYPE_ACID:
                c = (Color){ (unsigned char)std::clamp(80 + variation, 0, 255),
                             (unsigned char)std::clamp(240 + variation, 0, 255),
                             (unsigned char)std::clamp(40 + variation, 0, 255), 255 };
                break;
            case TYPE_FIRE:
                c = (Color){ 255, (unsigned char)(100 + rand() % 120), 20, 255 };
                life = 25 + rand() % 20;
                break;
            case TYPE_SMOKE:
                c = (Color){ 100, 100, 100, 180 };
                life = 40 + rand() % 30;
                break;
            case TYPE_WOOD:
                c = (Color){ (unsigned char)std::clamp(139 + variation, 0, 255),
                             (unsigned char)std::clamp(69 + variation, 0, 255),
                             (unsigned char)std::clamp(19 + variation, 0, 255), 255 };
                life = 100;
                break;
            case TYPE_GUNPOWDER:
                c = (Color){ (unsigned char)std::clamp(60 + variation, 0, 255),
                             (unsigned char)std::clamp(60 + variation, 0, 255),
                             (unsigned char)std::clamp(65 + variation, 0, 255), 255 };
                break;
            case TYPE_LAVA:
                c = (Color){ 255, (unsigned char)(60 + rand() % 60), 0, 255 };
                break;
            case TYPE_STEAM:
                c = (Color){ 200, 220, 240, 160 };
                life = 50 + rand() % 40;
                break;
            default:
                c = BLACK;
                break;
        }

        grid[idx] = { type, c, life, false };
        wake_chunk_at_pixel(x, y);
    }

    void create_explosion(int center_x, int center_y, int radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                int dist_sq = dx * dx + dy * dy;
                if (dist_sq <= radius * radius) {
                    int tx = center_x + dx;
                    int ty = center_y + dy;
                    if (!is_valid(tx, ty)) continue;

                    int idx = get_index(tx, ty);
                    ElementType t = grid[idx].type;

                    if (t == TYPE_STONE) continue;

                    if (t == TYPE_GUNPOWDER) {
                        grid[idx] = { TYPE_FIRE, (Color){ 255, 200, 50, 255 }, 20, false };
                    } else {
                        if (rand() % 100 < 70) {
                            set_particle(tx, ty, (rand() % 2 == 0) ? TYPE_FIRE : TYPE_SMOKE);
                        } else {
                            grid[idx] = { TYPE_EMPTY, BLACK, 0, false };
                        }
                    }
                    wake_chunk_at_pixel(tx, ty);
                }
            }
        }
    }

    void spawn_barrel(int start_x, int start_y, int w = 14, int h = 16) {
        for (int dy = 0; dy < h; ++dy) {
            for (int dx = 0; dx < w; ++dx) {
                int px = start_x + dx;
                int py = start_y + dy;
                if (!is_valid(px, py)) continue;

                if (dx == 0 || dx == w - 1 || dy == 0 || dy == h - 1) {
                    set_particle(px, py, TYPE_WOOD);
                } else {
                    set_particle(px, py, TYPE_GUNPOWDER);
                }
            }
        }
    }

    void update() {
        for (auto& p : grid) p.has_updated = false;

        active_chunk_count = 0;
        for (int cy = 0; cy < CHUNKS_Y; ++cy) {
            for (int cx = 0; cx < CHUNKS_X; ++cx) {
                int c_idx = get_chunk_index(cx, cy);
                chunks[c_idx].is_active = chunks[c_idx].should_step;
                chunks[c_idx].should_step = false;
                if (chunks[c_idx].is_active) active_chunk_count++;
            }
        }

        for (int cy = CHUNKS_Y - 1; cy >= 0; --cy) {
            for (int cx = 0; cx < CHUNKS_X; ++cx) {
                int c_idx = get_chunk_index(cx, cy);
                if (!chunks[c_idx].is_active) continue;

                int start_x = cx * CHUNK_SIZE;
                int start_y = cy * CHUNK_SIZE;
                int end_x = start_x + CHUNK_SIZE;
                int end_y = start_y + CHUNK_SIZE;

                for (int y = end_y - 1; y >= start_y; --y) {
                    bool left_to_right = (rand() % 2 == 0);
                    for (int i = 0; i < CHUNK_SIZE; ++i) {
                        int x = left_to_right ? (start_x + i) : (end_x - 1 - i);
                        int idx = get_index(x, y);
                        Particle& p = grid[idx];

                        if (p.type == TYPE_EMPTY || p.has_updated) continue;

                        switch (p.type) {
                            case TYPE_SAND:      update_sand(x, y); break;
                            case TYPE_GUNPOWDER: update_gunpowder(x, y); break;
                            case TYPE_WATER:     update_water(x, y); break;
                            case TYPE_LAVA:      update_lava(x, y); break;
                            case TYPE_ACID:      update_acid(x, y); break;
                            case TYPE_FIRE:      update_fire(x, y); break;
                            case TYPE_SMOKE:     update_gas(x, y); break;
                            case TYPE_STEAM:     update_gas(x, y); break;
                            case TYPE_WOOD:      update_wood(x, y); break;
                            default: break;
                        }
                    }
                }
            }
        }

        for (int i = 0; i < GRID_WIDTH * GRID_HEIGHT; ++i) {
            Color c = grid[i].color;
            pixel_buffer[i] = (c.a << 24) | (c.b << 16) | (c.g << 8) | c.r;
        }
    }

private:
    void swap_particles(int x1, int y1, int x2, int y2) {
        int idx1 = get_index(x1, y1);
        int idx2 = get_index(x2, y2);
        std::swap(grid[idx1], grid[idx2]);
        grid[idx2].has_updated = true;
        wake_chunk_at_pixel(x1, y1);
        wake_chunk_at_pixel(x2, y2);
    }

    void update_sand(int x, int y) {
        int below = y + 1;
        int dir = (rand() % 2 == 0) ? 1 : -1;

        if (below < GRID_HEIGHT) {
            ElementType b_type = grid[get_index(x, below)].type;
            if (b_type == TYPE_EMPTY || b_type == TYPE_WATER || b_type == TYPE_ACID) {
                swap_particles(x, y, x, below);
                return;
            }
            if (is_valid(x + dir, below) && (grid[get_index(x + dir, below)].type == TYPE_EMPTY || grid[get_index(x + dir, below)].type == TYPE_WATER)) {
                swap_particles(x, y, x + dir, below);
                return;
            }
            if (is_valid(x - dir, below) && (grid[get_index(x - dir, below)].type == TYPE_EMPTY || grid[get_index(x - dir, below)].type == TYPE_WATER)) {
                swap_particles(x, y, x - dir, below);
                return;
            }
        }
    }

    void update_gunpowder(int x, int y) {
        update_sand(x, y);
    }

    void update_water(int x, int y) {
        int below = y + 1;
        int dir = (rand() % 2 == 0) ? 1 : -1;

        if (below < GRID_HEIGHT && grid[get_index(x, below)].type == TYPE_EMPTY) {
            swap_particles(x, y, x, below);
            return;
        }
        if (below < GRID_HEIGHT && is_valid(x + dir, below) && grid[get_index(x + dir, below)].type == TYPE_EMPTY) {
            swap_particles(x, y, x + dir, below);
            return;
        }
        if (below < GRID_HEIGHT && is_valid(x - dir, below) && grid[get_index(x - dir, below)].type == TYPE_EMPTY) {
            swap_particles(x, y, x - dir, below);
            return;
        }
        if (is_valid(x + dir, y) && grid[get_index(x + dir, y)].type == TYPE_EMPTY) {
            swap_particles(x, y, x + dir, y);
            return;
        }
        if (is_valid(x - dir, y) && grid[get_index(x - dir, y)].type == TYPE_EMPTY) {
            swap_particles(x, y, x - dir, y);
            return;
        }
    }

    void update_lava(int x, int y) {
        int below = y + 1;

        auto react_water = [&](int tx, int ty) -> bool {
            if (!is_valid(tx, ty)) return false;
            int tidx = get_index(tx, ty);
            if (grid[tidx].type == TYPE_WATER) {
                set_particle(x, y, TYPE_STONE);
                set_particle(tx, ty, TYPE_STEAM);
                return true;
            }
            return false;
        };

        if (react_water(x, below) || react_water(x + 1, y) || react_water(x - 1, y) || react_water(x, y - 1)) return;

        if (rand() % 100 < 60) {
            update_water(x, y);
        }
    }

    void update_acid(int x, int y) {
        int below = y + 1;
        int dir = (rand() % 2 == 0) ? 1 : -1;

        auto dissolve = [&](int target_x, int target_y) -> bool {
            if (!is_valid(target_x, target_y)) return false;
            int target_idx = get_index(target_x, target_y);
            ElementType t = grid[target_idx].type;
            if (t != TYPE_EMPTY && t != TYPE_ACID && t != TYPE_STONE) {
                grid[get_index(x, y)] = { TYPE_EMPTY, BLACK, 0, false };
                set_particle(target_x, target_y, TYPE_SMOKE);
                wake_chunk_at_pixel(x, y);
                wake_chunk_at_pixel(target_x, target_y);
                return true;
            }
            return false;
        };

        if (below < GRID_HEIGHT && dissolve(x, below)) return;
        if (is_valid(x + dir, y) && dissolve(x + dir, y)) return;

        update_water(x, y);
    }

    void update_fire(int x, int y) {
        int idx = get_index(x, y);
        wake_chunk_at_pixel(x, y);

        if (grid[idx].life == 0) {
            grid[idx] = { TYPE_SMOKE, (Color){100, 100, 100, 150}, 30, false };
            return;
        }
        grid[idx].life--;

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                int nx = x + dx;
                int ny = y + dy;
                if (!is_valid(nx, ny)) continue;
                int n_idx = get_index(nx, ny);

                if (grid[n_idx].type == TYPE_GUNPOWDER) {
                    create_explosion(nx, ny, 12);
                    return;
                } else if (grid[n_idx].type == TYPE_WOOD) {
                    if (rand() % 100 < 25) {
                        grid[n_idx] = { TYPE_FIRE, (Color){ 255, 120, 20, 255 }, 40, false };
                        wake_chunk_at_pixel(nx, ny);
                    }
                }
            }
        }

        int up = y - 1;
        int dir = (rand() % 3) - 1;
        if (up >= 0 && is_valid(x + dir, up) && grid[get_index(x + dir, up)].type == TYPE_EMPTY) {
            swap_particles(x, y, x + dir, up);
        }
    }

    void update_gas(int x, int y) {
        int idx = get_index(x, y);
        wake_chunk_at_pixel(x, y);

        if (grid[idx].life == 0) {
            grid[idx] = { TYPE_EMPTY, BLACK, 0, false };
            return;
        }
        grid[idx].life--;

        int up = y - 1;
        int dir = (rand() % 3) - 1;
        if (up >= 0 && is_valid(x + dir, up) && grid[get_index(x + dir, up)].type == TYPE_EMPTY) {
            swap_particles(x, y, x + dir, up);
        }
    }

    void update_wood(int x, int y) {
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                int nx = x + dx;
                int ny = y + dy;
                if (!is_valid(nx, ny)) continue;
                ElementType nt = grid[get_index(nx, ny)].type;
                if (nt == TYPE_FIRE || nt == TYPE_LAVA) {
                    if (rand() % 100 < 10) {
                        grid[get_index(x, y)] = { TYPE_FIRE, (Color){ 255, 140, 30, 255 }, 35, false };
                        wake_chunk_at_pixel(x, y);
                        return;
                    }
                }
            }
        }
    }
};

// --- GLOBAL DEĞİŞKENLER ---
World world;
Texture2D screen_texture;
ElementType current_element = TYPE_SAND;
int brush_size = 3;
bool debug_chunks = false;

// --- EKRAN GÜNCELLEME VE ÇİZİM DÖNGÜSÜ ---
void UpdateDrawFrame(void) {
    if (IsKeyPressed(KEY_ONE))   current_element = TYPE_SAND;
    if (IsKeyPressed(KEY_TWO))   current_element = TYPE_WATER;
    if (IsKeyPressed(KEY_THREE)) current_element = TYPE_STONE;
    if (IsKeyPressed(KEY_FOUR))  current_element = TYPE_ACID;
    if (IsKeyPressed(KEY_FIVE))  current_element = TYPE_FIRE;
    if (IsKeyPressed(KEY_SIX))   current_element = TYPE_WOOD;
    if (IsKeyPressed(KEY_SEVEN)) current_element = TYPE_GUNPOWDER;
    if (IsKeyPressed(KEY_EIGHT)) current_element = TYPE_LAVA;
    if (IsKeyPressed(KEY_C))     world.clear();
    if (IsKeyPressed(KEY_F3))    debug_chunks = !debug_chunks;

    if (IsKeyPressed(KEY_B)) {
        Vector2 mouse_pos = GetMousePosition();
        world.spawn_barrel(mouse_pos.x / SCALE - 7, mouse_pos.y / SCALE - 8);
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 mouse_pos = GetMousePosition();
        int gx = mouse_pos.x / SCALE;
        int gy = mouse_pos.y / SCALE;
        ElementType place_type = IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? current_element : TYPE_EMPTY;

        for (int dy = -brush_size; dy <= brush_size; ++dy) {
            for (int dx = -brush_size; dx <= brush_size; ++dx) {
                if (dx*dx + dy*dy <= brush_size*brush_size) {
                    if (rand() % 100 < 80) {
                        world.set_particle(gx + dx, gy + dy, place_type);
                    }
                }
            }
        }
    }

    world.update();
    UpdateTexture(screen_texture, world.pixel_buffer);

    BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(
            screen_texture,
            (Rectangle){ 0, 0, (float)GRID_WIDTH, (float)GRID_HEIGHT },
            (Rectangle){ 0, 0, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT },
            (Vector2){ 0, 0 }, 0.0f, WHITE
        );

        if (debug_chunks) {
            for (int cy = 0; cy < CHUNKS_Y; ++cy) {
                for (int cx = 0; cx < CHUNKS_X; ++cx) {
                    int c_idx = world.get_chunk_index(cx, cy);
                    Color box_color = world.chunks[c_idx].is_active ? RED : DARKGRAY;
                    DrawRectangleLines(cx * CHUNK_SIZE * SCALE, cy * CHUNK_SIZE * SCALE,
                                       CHUNK_SIZE * SCALE, CHUNK_SIZE * SCALE,
                                       Fade(box_color, 0.4f));
                }
            }
        }

        DrawText("1:Kum 2:Su 3:Tas 4:Asit 5:Ates 6:Odun 7:Barut 8:Lav | B:Barut Ficisi | F3:Debug | C:Temizle", 10, 10, 16, RAYWHITE);
        DrawText(TextFormat("Aktif Chunk: %d / %d", world.active_chunk_count, CHUNKS_X * CHUNKS_Y), 10, 32, 16, GREEN);
        DrawFPS(SCREEN_WIDTH - 90, 10);
    EndDrawing();
}

// --- ANA FONKSİYON ---
int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Elementum - Pixel Physics Engine");

    Image screen_image = GenImageColor(GRID_WIDTH, GRID_HEIGHT, BLACK);
    screen_texture = LoadTextureFromImage(screen_image);
    UnloadImage(screen_image);

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        UpdateDrawFrame();
    }
    UnloadTexture(screen_texture);
    CloseWindow();
#endif

    return 0;
}