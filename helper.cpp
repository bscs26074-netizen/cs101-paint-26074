// Roll number: 26074
#include "helper.h"
#include "raylib.h"
#include <algorithm>
#include <cstring>

namespace {

bool window_open = false;
int cur_w = 0;
int cur_h = 0;
Texture2D canvas_tex = {0};
unsigned char* rgba_buf = nullptr;
int rgba_cap = 0;

void ensure_rgba_buffer(int w, int h) {
    int needed = w * h * 4;
    if (needed > rgba_cap) {
        delete[] rgba_buf;
        rgba_buf = new unsigned char[needed];
        rgba_cap = needed;
    }
}

void rebuild_texture(int w, int h) {
    if (canvas_tex.id != 0) {
        UnloadTexture(canvas_tex);
        canvas_tex = {0};
    }
    ensure_rgba_buffer(w, h);
    std::memset(rgba_buf, 255, static_cast<size_t>(w) * h * 4);
    Image init_img = {
        rgba_buf,
        w,
        h,
        1,
        PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
    };
    canvas_tex = LoadTextureFromImage(init_img);
    cur_w = w;
    cur_h = h;
}

int to_raylib_key(int key) {
    if (key >= 'a' && key <= 'z') {
        key = key - 'a' + 'A';
    }
    if (key == '[') return KEY_LEFT_BRACKET;
    if (key == ']') return KEY_RIGHT_BRACKET;
    return key;
}

} // namespace

bool display(Picture& img, int fps) {
    int w = std::max(1, std::min(img.W, 1000));
    int h = std::max(1, std::min(img.H, 1000));

    if (!window_open) {
        SetTargetFPS(fps > 0 ? fps : 60);
        InitWindow(w, h, "CS26B Paint - 26074");
        rebuild_texture(w, h);
        window_open = true;
    } else if (WindowShouldClose()) {
        close_display();
        return false;
    } else if (w != cur_w || h != cur_h) {
        SetWindowSize(w, h);
        rebuild_texture(w, h);
    }

    if (fps > 0) {
        SetTargetFPS(fps);
    }

    ensure_rgba_buffer(w, h);
    int y = 0;
    while (y < h) {
        int x = 0;
        while (x < w) {
            int idx = (y * w + x) * 4;
            rgba_buf[idx + 0] = img.pic[y][x][0];
            rgba_buf[idx + 1] = img.pic[y][x][1];
            rgba_buf[idx + 2] = img.pic[y][x][2];
            rgba_buf[idx + 3] = 255;
            x++;
        }
        y++;
    }

    UpdateTexture(canvas_tex, rgba_buf);

    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawTexture(canvas_tex, 0, 0, WHITE);
    EndDrawing();

    return true;
}

void close_display() {
    if (canvas_tex.id != 0) {
        UnloadTexture(canvas_tex);
        canvas_tex = {0};
    }
    delete[] rgba_buf;
    rgba_buf = nullptr;
    rgba_cap = 0;
    cur_w = 0;
    cur_h = 0;
    if (window_open) {
        CloseWindow();
        window_open = false;
    }
}

Position get_mouse_pos() {
    Position pos;
    pos.x = static_cast<int>(GetMouseX());
    pos.y = static_cast<int>(GetMouseY());
    return pos;
}

bool is_mouse_left_down() {
    return IsMouseButtonDown(MOUSE_BUTTON_LEFT);
}

bool is_mouse_left_pressed() {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool is_mouse_right_down() {
    return IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
}

bool is_mouse_right_pressed() {
    return IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
}

bool is_key_down(int key) {
    return IsKeyDown(to_raylib_key(key));
}

bool is_key_pressed(int key) {
    return IsKeyPressed(to_raylib_key(key));
}

double get_time() {
    return GetTime();
}