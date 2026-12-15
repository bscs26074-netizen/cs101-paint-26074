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