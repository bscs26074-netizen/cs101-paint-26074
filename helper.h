#ifndef HELPER_H
#define HELPER_H

#include "picture.h"

struct Position {
    int x;
    int y;
};

bool display(Picture& img, int fps);
void close_display();

Position get_mouse_pos();
bool is_mouse_left_down();
bool is_mouse_left_pressed();
bool is_mouse_right_down();
bool is_mouse_right_pressed();

bool is_key_down(int key);
bool is_key_pressed(int key);

double get_time();

#endif // HELPER_H