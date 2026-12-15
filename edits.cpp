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

bool valid_pic(const Picture& img) {
    return img.W > 0 && img.H > 0 && img.W <= 1000 && img.H <= 1000;
}

void set_px(Picture& img, int x, int y, unsigned char r, unsigned char g, unsigned char b) {
    if (!valid_pic(img)) return;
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

    int r = 0;
    while (r < height) {
        int dst_y = top_down ? r : (height - 1 - r);
        int x = 0;
        while (x < width) {
            unsigned char bgr[3];
            file.read(reinterpret_cast<char*>(bgr), 3);
            img.pic[dst_y][x][0] = bgr[2];
            img.pic[dst_y][x][1] = bgr[1];
            img.pic[dst_y][x][2] = bgr[0];
            x++;
        }
        if (padding > 0) {
            file.ignore(padding);
        }
        r++;
    }

    return true;
}

bool save_bmp(const Picture& img, const std::string& filename) {
    if (!valid_pic(img)) {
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
    int r = 0;
    while (r < img.H) {
        int src_y = img.H - 1 - r;
        int x = 0;
        while (x < img.W) {
            unsigned char b = img.pic[src_y][x][2];
            unsigned char g = img.pic[src_y][x][1];
            unsigned char r_ch = img.pic[src_y][x][0];
            file.put(static_cast<char>(b));
            file.put(static_cast<char>(g));
            file.put(static_cast<char>(r_ch));
            x++;
        }
        int p = 0;
        while (p < padding) {
            file.put(static_cast<char>(pad_zero));
            p++;
        }
        r++;
    }

    return true;
}

void red(Picture& img) {
    if (!valid_pic(img)) return;
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            img.pic[y][x][1] = 0;
            img.pic[y][x][2] = 0;
            x++;
        }
        y++;
    }
}

void grey(Picture& img) {
    if (!valid_pic(img)) return;
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            int r = img.pic[y][x][0];
            int g = img.pic[y][x][1];
            int b = img.pic[y][x][2];
            int avg = (r * 30 + g * 59 + b * 11) / 100;
            unsigned char gv = clamp_byte(avg);
            img.pic[y][x][0] = gv;
            img.pic[y][x][1] = gv;
            img.pic[y][x][2] = gv;
            x++;
        }
        y++;
    }
}

void tint(Picture& img, int dr, int dg, int db) {
    if (!valid_pic(img)) return;
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            img.pic[y][x][0] = clamp_byte(static_cast<int>(img.pic[y][x][0]) + dr);
            img.pic[y][x][1] = clamp_byte(static_cast<int>(img.pic[y][x][1]) + dg);
            img.pic[y][x][2] = clamp_byte(static_cast<int>(img.pic[y][x][2]) + db);
            x++;
        }
        y++;
    }
}

int read_number(const std::string& prompt_label, int default_val, int min_val, int max_val) {
    (void)prompt_label;
    if (min_val > max_val) std::swap(min_val, max_val);
    int val = default_val;
    if (val < min_val) val = min_val;
    if (val > max_val) val = max_val;
    return val;
}

void stretch(Picture& img, int new_w, int new_h) {
    if (!valid_pic(img)) return;
    int tw = clamp_dim(new_w);
    int th = clamp_dim(new_h);

    Picture temp;
    temp.W = tw;
    temp.H = th;

    int y = 0;
    while (y < th) {
        int sy = (y * img.H) / th;
        if (sy >= img.H) sy = img.H - 1;
        int x = 0;
        while (x < tw) {
            int sx = (x * img.W) / tw;
            if (sx >= img.W) sx = img.W - 1;
            temp.pic[y][x][0] = img.pic[sy][sx][0];
            temp.pic[y][x][1] = img.pic[sy][sx][1];
            temp.pic[y][x][2] = img.pic[sy][sx][2];
            x++;
        }
        y++;
    }

    img = temp;
}

void scale(Picture& img, double factor) {
    if (!valid_pic(img)) return;
    if (factor <= 0.05) factor = 0.05;
    int nw = static_cast<int>(std::round(img.W * factor));
    int nh = static_cast<int>(std::round(img.H * factor));
    stretch(img, nw, nh);
}

void crop(Picture& img, int x1, int y1, int x2, int y2) {
    if (!valid_pic(img)) return;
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

    int y = 0;
    while (y < ch) {
        int x = 0;
        while (x < cw) {
            temp.pic[y][x][0] = img.pic[y1 + y][x1 + x][0];
            temp.pic[y][x][1] = img.pic[y1 + y][x1 + x][1];
            temp.pic[y][x][2] = img.pic[y1 + y][x1 + x][2];
            x++;
        }
        y++;
    }

    img = temp;
}

void border(Picture& img, int thickness, unsigned char r, unsigned char g, unsigned char b) {
    if (!valid_pic(img) || thickness <= 0) return;
    int nw = clamp_dim(img.W + thickness * 2);
    int nh = clamp_dim(img.H + thickness * 2);

    int actual_t = std::min(thickness, std::min((nw - 1) / 2, (nh - 1) / 2));
    if (actual_t <= 0) return;

    Picture temp;
    temp.W = nw;
    temp.H = nh;

    int y = 0;
    while (y < nh) {
        int x = 0;
        while (x < nw) {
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
            x++;
        }
        y++;
    }

    img = temp;
}

void frame(Picture& img, int thickness, unsigned char r, unsigned char g, unsigned char b) {
    if (!valid_pic(img) || thickness <= 0) return;
    int t = 0;
    while (t < thickness) {
        if (t >= img.W || t >= img.H) break;
        int x = 0;
        while (x < img.W) {
            set_px(img, x, t, r, g, b);
            set_px(img, x, img.H - 1 - t, r, g, b);
            x++;
        }
        int y = 0;
        while (y < img.H) {
            set_px(img, t, y, r, g, b);
            set_px(img, img.W - 1 - t, y, r, g, b);
            y++;
        }
        t++;
    }
}

void mirror(Picture& img, bool horizontal) {
    if (!valid_pic(img)) return;
    if (horizontal) {
        int y = 0;
        while (y < img.H) {
            int x = 0;
            while (x < img.W / 2) {
                int rx = img.W - 1 - x;
                int c = 0;
                while (c < 3) {
                    std::swap(img.pic[y][x][c], img.pic[y][rx][c]);
                    c++;
                }
                x++;
            }
            y++;
        }
    } else {
        int y = 0;
        while (y < img.H / 2) {
            int by = img.H - 1 - y;
            int x = 0;
            while (x < img.W) {
                int c = 0;
                while (c < 3) {
                    std::swap(img.pic[y][x][c], img.pic[by][x][c]);
                    c++;
                }
                x++;
            }
            y++;
        }
    }
}

void line(Picture& img, int x0, int y0, int x1, int y1, unsigned char r, unsigned char g, unsigned char b, int thickness) {
    if (!valid_pic(img)) return;
    if (thickness < 1) thickness = 1;
    int half = thickness / 2;

    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        int oy = -half;
        while (oy <= half) {
            int ox = -half;
            while (ox <= half) {
                set_px(img, x0 + ox, y0 + oy, r, g, b);
                ox++;
            }
            oy++;
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void rectangle(Picture& img, int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b, bool filled) {
    if (!valid_pic(img) || w == 0 || h == 0) return;
    int x_start = (w > 0) ? x : x + w;
    int x_end = (w > 0) ? x + w : x;
    int y_start = (h > 0) ? y : y + h;
    int y_end = (h > 0) ? y + h : y;

    if (filled) {
        int py = y_start;
        while (py <= y_end) {
            int px = x_start;
            while (px <= x_end) {
                set_px(img, px, py, r, g, b);
                px++;
            }
            py++;
        }
    } else {
        line(img, x_start, y_start, x_end, y_start, r, g, b, 1);
        line(img, x_end, y_start, x_end, y_end, r, g, b, 1);
        line(img, x_end, y_end, x_start, y_end, r, g, b, 1);
        line(img, x_start, y_end, x_start, y_start, r, g, b, 1);
    }
}

void circle(Picture& img, int cx, int cy, int radius, unsigned char r, unsigned char g, unsigned char b, bool filled) {
    if (!valid_pic(img) || radius <= 0) return;
    if (filled) {
        int dy = -radius;
        while (dy <= radius) {
            int dx = -radius;
            while (dx <= radius) {
                if (dx * dx + dy * dy <= radius * radius) {
                    set_px(img, cx + dx, cy + dy, r, g, b);
                }
                dx++;
            }
            dy++;
        }
    } else {
        int steps = std::max(24, radius * 6);
        const double pi = 3.14159265358979323846;
        int i = 0;
        while (i <= steps) {
            double ang = (2.0 * pi * i) / steps;
            int px = cx + static_cast<int>(std::round(radius * std::cos(ang)));
            int py = cy + static_cast<int>(std::round(radius * std::sin(ang)));
            set_px(img, px, py, r, g, b);
            i++;
        }
    }
}

void triangle(Picture& img, int x1, int y1, int x2, int y2, int x3, int y3, unsigned char r, unsigned char g, unsigned char b, bool filled) {
    if (!valid_pic(img)) return;
    line(img, x1, y1, x2, y2, r, g, b, 1);
    line(img, x2, y2, x3, y3, r, g, b, 1);
    line(img, x3, y3, x1, y1, r, g, b, 1);

    if (filled) {
        int min_x = std::min({x1, x2, x3});
        int max_x = std::max({x1, x2, x3});
        int min_y = std::min({y1, y2, y3});
        int max_y = std::max({y1, y2, y3});

        auto edge = [](int ax, int ay, int bx, int by, int px, int py) {
            return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
        };

        int py = min_y;
        while (py <= max_y) {
            int px = min_x;
            while (px <= max_x) {
                long long w0 = edge(x2, y2, x3, y3, px, py);
                long long w1 = edge(x3, y3, x1, y1, px, py);
                long long w2 = edge(x1, y1, x2, y2, px, py);
                bool has_neg = (w0 < 0) || (w1 < 0) || (w2 < 0);
                bool has_pos = (w0 > 0) || (w1 > 0) || (w2 > 0);
                if (!(has_neg && has_pos)) {
                    set_px(img, px, py, r, g, b);
                }
                px++;
            }
            py++;
        }
    }
}

void arc(Picture& img, int cx, int cy, int radius, int start_deg, int end_deg, unsigned char r, unsigned char g, unsigned char b) {
    if (!valid_pic(img) || radius <= 0) return;
    if (end_deg < start_deg) std::swap(start_deg, end_deg);
    int span = end_deg - start_deg;
    int steps = std::max(12, span * 2);
    const double pi = 3.14159265358979323846;

    int i = 0;
    while (i <= steps) {
        double deg = start_deg + (static_cast<double>(span) * i) / steps;
        double rad = deg * pi / 180.0;
        int px = cx + static_cast<int>(std::round(radius * std::cos(rad)));
        int py = cy + static_cast<int>(std::round(radius * std::sin(rad)));
        set_px(img, px, py, r, g, b);
        i++;
    }
}

void shape(Picture& img, const int xs[], const int ys[], int count, unsigned char r, unsigned char g, unsigned char b, bool closed) {
    if (!valid_pic(img) || count < 2 || xs == nullptr || ys == nullptr) return;
    int i = 0;
    while (i < count - 1) {
        line(img, xs[i], ys[i], xs[i + 1], ys[i + 1], r, g, b, 1);
        i++;
    }
    if (closed && count >= 3) {
        line(img, xs[count - 1], ys[count - 1], xs[0], ys[0], r, g, b, 1);
    }
}

void text(Picture& img, int x, int y, const std::string& str, unsigned char r, unsigned char g, unsigned char b, int pixel_scale) {
    if (!valid_pic(img)) return;
    if (pixel_scale < 1) pixel_scale = 1;
    auto draw_glyph = [&](int gx, int gy, char ch) {
        const char* rows[7] = {
            ".....",
            ".....",
            ".....",
            ".....",
            ".....",
            ".....",
            "....."
        };

        switch (ch) {
            case 'A': rows[0]=".###."; rows[1]="#...#"; rows[2]="#...#"; rows[3]="#####"; rows[4]="#...#"; rows[5]="#...#"; rows[6]="#...#"; break;
            case 'B': rows[0]="####."; rows[1]="#...#"; rows[2]="#...#"; rows[3]="####."; rows[4]="#...#"; rows[5]="#...#"; rows[6]="####."; break;
            case 'C': rows[0]=".####"; rows[1]="#...."; rows[2]="#...."; rows[3]="#...."; rows[4]="#...."; rows[5]="#...."; rows[6]=".####"; break;
            case 'D': rows[0]="####."; rows[1]="#...#"; rows[2]="#...#"; rows[3]="####."; rows[4]="#...#"; rows[5]="#...#"; rows[6]="####."; break;
            case 'E': rows[0]="#####"; rows[1]="#...."; rows[2]="#...."; rows[3]="####."; rows[4]="#...."; rows[5]="#...."; rows[6]="#####"; break;
            case 'F': rows[0]="#####"; rows[1]="#...."; rows[2]="#...."; rows[3]="####."; rows[4]="#...."; rows[5]="#...."; rows[6]="#...."; break;
            case 'G': rows[0]=".####"; rows[1]="#...."; rows[2]="#...."; rows[3]="#.###"; rows[4]="#...#"; rows[5]="#...#"; rows[6]=".####"; break;
            case 'H': rows[0]="#...#"; rows[1]="#...#"; rows[2]="#...#"; rows[3]="#####"; rows[4]="#...#"; rows[5]="#...#"; rows[6]="#...#"; break;
            case 'I': rows[0]="#####"; rows[1]="..#.."; rows[2]="..#.."; rows[3]="..#.."; rows[4]="..#.."; rows[5]="..#.."; rows[6]="#####"; break;
            case 'L': rows[0]="#...."; rows[1]="#...."; rows[2]="#...."; rows[3]="#...."; rows[4]="#...."; rows[5]="#...."; rows[6]="#####"; break;
            case 'M': rows[0]="#...#"; rows[1]="##.##"; rows[2]="#.#.#"; rows[3]="#...#"; rows[4]="#...#"; rows[5]="#...#"; rows[6]="#...#"; break;
            case 'N': rows[0]="#...#"; rows[1]="##..#"; rows[2]="#.#.#"; rows[3]="#..##"; rows[4]="#...#"; rows[5]="#...#"; rows[6]="#...#"; break;
            case 'O': rows[0]=".###."; rows[1]="#...#"; rows[2]="#...#"; rows[3]="#...#"; rows[4]="#...#"; rows[5]="#...#"; rows[6]=".###."; break;
            case 'P': rows[0]="####."; rows[1]="#...#"; rows[2]="#...#"; rows[3]="####."; rows[4]="#...."; rows[5]="#...."; rows[6]="#...."; break;
            case 'R': rows[0]="####."; rows[1]="#...#"; rows[2]="#...#"; rows[3]="####."; rows[4]="#.#.."; rows[5]="#..#."; rows[6]="#...#"; break;
            case 'S': rows[0]=".####"; rows[1]="#...."; rows[2]="#...."; rows[3]=".###."; rows[4]="....#"; rows[5]="....#"; rows[6]="####."; break;
            case 'T': rows[0]="#####"; rows[1]="..#.."; rows[2]="..#.."; rows[3]="..#.."; rows[4]="..#.."; rows[5]="..#.."; rows[6]="..#.."; break;
            case 'U': rows[0]="#...#"; rows[1]="#...#"; rows[2]="#...#"; rows[3]="#...#"; rows[4]="#...#"; rows[5]="#...#"; rows[6]=".###."; break;
            case '0': rows[0]=".###."; rows[1]="#...#"; rows[2]="#..##"; rows[3]="#.#.#"; rows[4]="#...#"; rows[5]="#...#"; rows[6]=".###."; break;
            case '1': rows[0]="..#.."; rows[1]=".##.."; rows[2]="..#.."; rows[3]="..#.."; rows[4]="..#.."; rows[5]="..#.."; rows[6]="#####"; break;
            case '2': rows[0]=".###."; rows[1]="#...#"; rows[2]="....#"; rows[3]="..##."; rows[4]=".#..."; rows[5]="#...."; rows[6]="#####"; break;
            case ':': rows[0]="....."; rows[1]="..#.."; rows[2]="..#.."; rows[3]="....."; rows[4]="..#.."; rows[5]="..#.."; rows[6]="....."; break;
            default: break;
        }

        int ry = 0;
        while (ry < 7) {
            int rx = 0;
            while (rx < 5) {
                if (rows[ry][rx] == '#') {
                    rectangle(img, gx + rx * pixel_scale, gy + ry * pixel_scale,
                              pixel_scale - 1, pixel_scale - 1, r, g, b, true);
                }
                rx++;
            }
            ry++;
        }
    };

    int cursor_x = x;
    size_t i = 0;
    while (i < str.size()) {
        char c = str[i];
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
        draw_glyph(cursor_x, y, c);
        cursor_x += 6 * pixel_scale;
        i++;
    }
}