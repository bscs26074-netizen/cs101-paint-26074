// Roll number: 26074
#include "picture.h"
#include "helper.h"
#include <iostream>
#include <string>

Picture img;
Picture undo_img;

namespace {

void save_undo() {
    undo_img = img;
}

void clear_canvas(Picture& target, unsigned char r, unsigned char g, unsigned char b) {
    for (int y = 0; y < target.H; y++) {
        for (int x = 0; x < target.W; x++) {
            target.pic[y][x][0] = r;
            target.pic[y][x][1] = g;
            target.pic[y][x][2] = b;
        }
    }
}

void print_controls() {
    std::cout << "=== CS26B Paint Controls ===\n";
    std::cout << "Left drag: freehand line | Right click: stamp circle\n";
    std::cout << "1/2/3/4: pen color presets | N: clear canvas\n";
    std::cout << "L: line | B: rect outline | F: filled rect | C: circle\n";
    std::cout << "T: triangle | A: arc | P: polygon shape | X: text label\n";
    std::cout << "R: red filter | G: grey filter | I: tint\n";
    std::cout << "M: mirror horiz | V: mirror vert | K: border | E: frame\n";
    std::cout << "Z: crop center | [ / ]: scale down / up | H: stretch\n";
    std::cout << "O: load sample.bmp | S: save output.bmp | U: undo | Q: quit\n";
}

} // namespace

int main() {
    img.W = 800;
    img.H = 600;
    clear_canvas(img, 255, 255, 255);
    undo_img = img;

    print_controls();

    unsigned char pen_r = 0;
    unsigned char pen_g = 0;
    unsigned char pen_b = 0;

    bool has_prev_mouse = false;
    int prev_mx = 0;
    int prev_my = 0;

    while (true) {
        int key = getKey();
        if (key == 'q' || key == 'Q') {
            break;
        }

        if (key == '1') { pen_r = 0; pen_g = 0; pen_b = 0; }
        else if (key == '2') { pen_r = 220; pen_g = 30; pen_b = 30; }
        else if (key == '3') { pen_r = 20; pen_g = 140; pen_b = 60; }
        else if (key == '4') { pen_r = 30; pen_g = 90; pen_b = 220; }
        else if (key == 'n' || key == 'N') {
            save_undo();
            clear_canvas(img, 255, 255, 255);
        } else if (key == 'u' || key == 'U') {
            img = undo_img;
        } else if (key == 'l' || key == 'L') {
            save_undo();
            int t = read_number("Line thickness", 3, 1, 20);
            line(img, img.W / 4, img.H / 4, (img.W * 3) / 4, (img.H * 3) / 4, pen_r, pen_g, pen_b, t);
        } else if (key == 'b' || key == 'B') {
            save_undo();
            rectangle(img, img.W / 4, img.H / 4, img.W / 2, img.H / 2, pen_r, pen_g, pen_b, false);
        } else if (key == 'f' || key == 'F') {
            save_undo();
            rectangle(img, img.W / 4, img.H / 4, img.W / 2, img.H / 2, pen_r, pen_g, pen_b, true);
        } else if (key == 'c' || key == 'C') {
            save_undo();
            int rad = read_number("Circle radius", 80, 5, 400);
            circle(img, img.W / 2, img.H / 2, rad, pen_r, pen_g, pen_b, false);
        } else if (key == 't' || key == 'T') {
            save_undo();
            triangle(img, img.W / 2, img.H / 5, img.W / 4, (img.H * 4) / 5, (img.W * 3) / 4, (img.H * 4) / 5, pen_r, pen_g, pen_b, false);
        } else if (key == 'a' || key == 'A') {
            save_undo();
            arc(img, img.W / 2, img.H / 2, 110, 0, 180, pen_r, pen_g, pen_b);
        } else if (key == 'p' || key == 'P') {
            save_undo();
            int poly_x[4] = {img.W / 2, (img.W * 3) / 4, img.W / 2, img.W / 4};
            int poly_y[4] = {img.H / 5, img.H / 2, (img.H * 4) / 5, img.H / 2};
            shape(img, poly_x, poly_y, 4, pen_r, pen_g, pen_b, true);
        } else if (key == 'x' || key == 'X') {
            save_undo();
            text(img, 40, 40, "CS26B 26074", pen_r, pen_g, pen_b, 3);
        } else if (key == 'r' || key == 'R') {
            save_undo();
            red(img);
        } else if (key == 'g' || key == 'G') {
            save_undo();
            grey(img);
        } else if (key == 'i' || key == 'I') {
            save_undo();
            tint(img, 25, 15, -10);
        } else if (key == 'm' || key == 'M') {
            save_undo();
            mirror(img, true);
        } else if (key == 'v' || key == 'V') {
            save_undo();
            mirror(img, false);
        } else if (key == 'k' || key == 'K') {
            save_undo();
            border(img, 20, 40, 40, 40);
        } else if (key == 'e' || key == 'E') {
            save_undo();
            frame(img, 12, pen_r, pen_g, pen_b);
        } else if (key == 'z' || key == 'Z') {
            save_undo();
            crop(img, img.W / 6, img.H / 6, (img.W * 5) / 6, (img.H * 5) / 6);
        } else if (key == '[') {
            save_undo();
            scale(img, 0.8);
        } else if (key == ']') {
            save_undo();
            scale(img, 1.25);
        } else if (key == 'h' || key == 'H') {
            save_undo();
            stretch(img, 640, 480);
        } else if (key == 'o' || key == 'O') {
            save_undo();
            load_bmp(img, "sample.bmp");
        } else if (key == 's' || key == 'S') {
            save_bmp(img, "output.bmp");
        }

        int mx = getMouseX();
        int my = getMouseY();
        if (isLeftMouseDown()) {
            if (has_prev_mouse) {
                line(img, prev_mx, prev_my, mx, my, pen_r, pen_g, pen_b, 3);
            }
            prev_mx = mx;
            prev_my = my;
            has_prev_mouse = true;
        } else {
            has_prev_mouse = false;
        }

        if (isRightMouseDown()) {
            circle(img, mx, my, 18, pen_r, pen_g, pen_b, true);
        }

        presentPicture(img);
    }

    return 0;
}