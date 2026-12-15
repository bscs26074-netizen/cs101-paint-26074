// Roll number: 26074
#include "picture.h"
#include <fstream>
#include <iostream>
#include <cmath>
#include <algorithm>

namespace {

unsigned char clamp_byte(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<unsigned char>(v);
}

int clamp_dim(int v) {
    if (v < 1) return 1;
    if (v > 1000) return 1000;
    return v;
}

void set_px(Picture& img, int x, int y, unsigned char r, unsigned char g, unsigned char b) {
    if (x >= 0 && x < img.W && y >= 0 && y < img.H) {
        img.pic[y][x][0] = r;
        img.pic[y][x][1] = g;
        img.pic[y][x][2] = b;
    }
}

unsigned int read_u16_le(std::ifstream& f) {
    unsigned char b[2];
    f.read(reinterpret_cast<char*>(b), 2);
    return static_cast<unsigned int>(b[0]) | (static_cast<unsigned int>(b[1]) << 8);
}

unsigned int read_u32_le(std::ifstream& f) {
    unsigned char b[4];
    f.read(reinterpret_cast<char*>(b), 4);
    return static_cast<unsigned int>(b[0]) |
           (static_cast<unsigned int>(b[1]) << 8) |
           (static_cast<unsigned int>(b[2]) << 16) |
           (static_cast<unsigned int>(b[3]) << 24);
}

void write_u16_le(std::ofstream& f, unsigned int val) {
    unsigned char b[2];
    b[0] = static_cast<unsigned char>(val & 0xFF);
    b[1] = static_cast<unsigned char>((val >> 8) & 0xFF);
    f.write(reinterpret_cast<const char*>(b), 2);
}

void write_u32_le(std::ofstream& f, unsigned int val) {
    unsigned char b[4];
    b[0] = static_cast<unsigned char>(val & 0xFF);
    b[1] = static_cast<unsigned char>((val >> 8) & 0xFF);
    b[2] = static_cast<unsigned char>((val >> 16) & 0xFF);
    b[3] = static_cast<unsigned char>((val >> 24) & 0xFF);
    f.write(reinterpret_cast<const char*>(b), 4);
}

} // namespace

bool load_bmp(Picture& img, const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cout << "Could not open BMP file: " << filename << "\n";
        return false;
    }

    unsigned char sig0 = 0, sig1 = 0;
    file.read(reinterpret_cast<char*>(&sig0), 1);
    file.read(reinterpret_cast<char*>(&sig1), 1);
    if (sig0 != 'B' || sig1 != 'M') {
        std::cout << "Invalid BMP signature.\n";
        return false;
    }

    read_u32_le(file);
    read_u32_le(file);
    unsigned int data_offset = read_u32_le(file);

    unsigned int dib_size = read_u32_le(file);
    if (dib_size < 40) {
        std::cout << "Unsupported BMP header size.\n";
        return false;
    }

    int width = static_cast<int>(read_u32_le(file));
    int height = static_cast<int>(read_u32_le(file));
    unsigned int planes = read_u16_le(file);
    unsigned int bpp = read_u16_le(file);
    unsigned int compression = read_u32_le(file);

    if (planes != 1 || bpp != 24 || compression != 0) {
        std::cout << "Only uncompressed 24-bit BMP files are supported.\n";
        return false;
    }

    bool top_down = false;
    if (height < 0) {
        top_down = true;
        height = -height;
    }

    if (width <= 0 || height <= 0 || width > 1000 || height > 1000) {
        std::cout << "BMP dimensions out of range (1..1000).\n";
        return false;
    }

    file.seekg(static_cast<std::streamoff>(data_offset), std::ios::beg);

    int row_bytes = width * 3;
    int padding = (4 - (row_bytes % 4)) % 4;

    img.W = width;
    img.H = height;

    for (int r = 0; r < height; r++) {
        int dst_y = top_down ? r : (height - 1 - r);
        for (int x = 0; x < width; x++) {
            unsigned char bgr[3];
            file.read(reinterpret_cast<char*>(bgr), 3);
            img.pic[dst_y][x][0] = bgr[2];
            img.pic[dst_y][x][1] = bgr[1];
            img.pic[dst_y][x][2] = bgr[0];
        }
        if (padding > 0) {
            file.ignore(padding);
        }
    }

    return true;
}

bool save_bmp(const Picture& img, const std::string& filename) {
    if (img.W <= 0 || img.H <= 0 || img.W > 1000 || img.H > 1000) {
        return false;
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    int row_bytes = img.W * 3;
    int padding = (4 - (row_bytes % 4)) % 4;
    unsigned int pixel_data_size = static_cast<unsigned int>((row_bytes + padding) * img.H);
    unsigned int header_size = 14 + 40;
    unsigned int file_size = header_size + pixel_data_size;

    file.put('B');
    file.put('M');
    write_u32_le(file, file_size);
    write_u32_le(file, 0);
    write_u32_le(file, header_size);

    write_u32_le(file, 40);
    write_u32_le(file, static_cast<unsigned int>(img.W));
    write_u32_le(file, static_cast<unsigned int>(img.H));
    write_u16_le(file, 1);
    write_u16_le(file, 24);
    write_u32_le(file, 0);
    write_u32_le(file, pixel_data_size);
    write_u32_le(file, 2835);
    write_u32_le(file, 2835);
    write_u32_le(file, 0);
    write_u32_le(file, 0);

    unsigned char pad_zero = 0;
    for (int r = 0; r < img.H; r++) {
        int src_y = img.H - 1 - r;
        for (int x = 0; x < img.W; x++) {
            unsigned char b = img.pic[src_y][x][2];
            unsigned char g = img.pic[src_y][x][1];
            unsigned char r_ch = img.pic[src_y][x][0];
            file.put(static_cast<char>(b));
            file.put(static_cast<char>(g));
            file.put(static_cast<char>(r_ch));
        }
        for (int p = 0; p < padding; p++) {
            file.put(static_cast<char>(pad_zero));
        }
    }

    return true;
}

void red(Picture& img) {
    for (int y = 0; y < img.H; y++) {
        for (int x = 0; x < img.W; x++) {
            img.pic[y][x][1] = 0;
            img.pic[y][x][2] = 0;
        }
    }
}

void grey(Picture& img) {
    for (int y = 0; y < img.H; y++) {
        for (int x = 0; x < img.W; x++) {
            int r = img.pic[y][x][0];
            int g = img.pic[y][x][1];
            int b = img.pic[y][x][2];
            int avg = (r * 30 + g * 59 + b * 11) / 100;
            unsigned char gv = clamp_byte(avg);
            img.pic[y][x][0] = gv;
            img.pic[y][x][1] = gv;
            img.pic[y][x][2] = gv;
        }
    }
}

void tint(Picture& img, int dr, int dg, int db) {
    for (int y = 0; y < img.H; y++) {
        for (int x = 0; x < img.W; x++) {
            img.pic[y][x][0] = clamp_byte(static_cast<int>(img.pic[y][x][0]) + dr);
            img.pic[y][x][1] = clamp_byte(static_cast<int>(img.pic[y][x][1]) + dg);
            img.pic[y][x][2] = clamp_byte(static_cast<int>(img.pic[y][x][2]) + db);
        }
    }
}

int read_number(const std::string& prompt_label, int default_val, int min_val, int max_val) {
    (void)prompt_label;
    int val = default_val;
    if (val < min_val) val = min_val;
    if (val > max_val) val = max_val;
    return val;
}

void stretch(Picture& img, int new_w, int new_h) {
    int tw = clamp_dim(new_w);
    int th = clamp_dim(new_h);
    if (img.W <= 0 || img.H <= 0) return;

    Picture temp;
    temp.W = tw;
    temp.H = th;

    for (int y = 0; y < th; y++) {
        int sy = (y * img.H) / th;
        if (sy >= img.H) sy = img.H - 1;
        for (int x = 0; x < tw; x++) {
            int sx = (x * img.W) / tw;
            if (sx >= img.W) sx = img.W - 1;
            temp.pic[y][x][0] = img.pic[sy][sx][0];
            temp.pic[y][x][1] = img.pic[sy][sx][1];
            temp.pic[y][x][2] = img.pic[sy][sx][2];
        }
    }

    img = temp;
}

void scale(Picture& img, double factor) {
    if (factor <= 0.05) factor = 0.05;
    int nw = static_cast<int>(std::round(img.W * factor));
    int nh = static_cast<int>(std::round(img.H * factor));
    stretch(img, nw, nh);
}

void crop(Picture& img, int x1, int y1, int x2, int y2) {
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);

    x1 = std::max(0, std::min(x1, img.W - 1));
    y1 = std::max(0, std::min(y1, img.H - 1));
    x2 = std::max(0, std::min(x2, img.W - 1));
    y2 = std::max(0, std::min(y2, img.H - 1));

    int cw = x2 - x1 + 1;
    int ch = y2 - y1 + 1;
    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;

    Picture temp;
    temp.W = cw;
    temp.H = ch;

    for (int y = 0; y < ch; y++) {
        for (int x = 0; x < cw; x++) {
            temp.pic[y][x][0] = img.pic[y1 + y][x1 + x][0];
            temp.pic[y][x][1] = img.pic[y1 + y][x1 + x][1];
            temp.pic[y][x][2] = img.pic[y1 + y][x1 + x][2];
        }
    }

    img = temp;
}

void border(Picture& img, int thickness, unsigned char r, unsigned char g, unsigned char b) {
    if (thickness <= 0) return;
    int nw = img.W + thickness * 2;
    int nh = img.H + thickness * 2;
    if (nw > 1000) nw = 1000;
    if (nh > 1000) nh = 1000;

    int actual_t = std::min(thickness, std::min((nw - 1) / 2, (nh - 1) / 2));
    if (actual_t <= 0) return;

    Picture temp;
    temp.W = nw;
    temp.H = nh;

    for (int y = 0; y < nh; y++) {
        for (int x = 0; x < nw; x++) {
            bool in_inner = (x >= actual_t && x < actual_t + img.W &&
                             y >= actual_t && y < actual_t + img.H &&
                             (x - actual_t) < img.W && (y - actual_t) < img.H);
            if (in_inner) {
                temp.pic[y][x][0] = img.pic[y - actual_t][x - actual_t][0];
                temp.pic[y][x][1] = img.pic[y - actual_t][x - actual_t][1];
                temp.pic[y][x][2] = img.pic[y - actual_t][x - actual_t][2];
            } else {
                temp.pic[y][x][0] = r;
                temp.pic[y][x][1] = g;
                temp.pic[y][x][2] = b;
            }
        }
    }

    img = temp;
}

void frame(Picture& img, int thickness, unsigned char r, unsigned char g, unsigned char b) {
    if (thickness <= 0) return;
    for (int t = 0; t < thickness; t++) {
        if (t >= img.W || t >= img.H) break;
        for (int x = 0; x < img.W; x++) {
            set_px(img, x, t, r, g, b);
            set_px(img, x, img.H - 1 - t, r, g, b);
        }
        for (int y = 0; y < img.H; y++) {
            set_px(img, t, y, r, g, b);
            set_px(img, img.W - 1 - t, y, r, g, b);
        }
    }
}

void mirror(Picture& img, bool horizontal) {
    if (horizontal) {
        for (int y = 0; y < img.H; y++) {
            for (int x = 0; x < img.W / 2; x++) {
                int rx = img.W - 1 - x;
                for (int c = 0; c < 3; c++) {
                    std::swap(img.pic[y][x][c], img.pic[y][rx][c]);
                }
            }
        }
    } else {
        for (int y = 0; y < img.H / 2; y++) {
            int by = img.H - 1 - y;
            for (int x = 0; x < img.W; x++) {
                for (int c = 0; c < 3; c++) {
                    std::swap(img.pic[y][x][c], img.pic[by][x][c]);
                }
            }
        }
    }
}