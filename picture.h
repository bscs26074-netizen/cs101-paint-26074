// Roll number: 26074
#ifndef PICTURE_H
#define PICTURE_H

#include <string>

struct Picture {
    unsigned char pic[1000][1000][3];
    int W;
    int H;
};

// Image file I/O (24-bit uncompressed BMP)
bool load_bmp(Picture& img, const std::string& filename);
bool save_bmp(const Picture& img, const std::string& filename);

// Resizing, cropping, framing, mirroring
void stretch(Picture& img, int new_w, int new_h);
void scale(Picture& img, double factor);
void crop(Picture& img, int x1, int y1, int x2, int y2);
void border(Picture& img, int thickness, unsigned char r, unsigned char g, unsigned char b);
void frame(Picture& img, int thickness, unsigned char r, unsigned char g, unsigned char b);
void mirror(Picture& img, bool horizontal = true);

// Drawing primitives and text
void line(Picture& img, int x0, int y0, int x1, int y1, unsigned char r, unsigned char g, unsigned char b, int thickness = 1);
void rectangle(Picture& img, int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b, bool filled = false);
void circle(Picture& img, int cx, int cy, int radius, unsigned char r, unsigned char g, unsigned char b, bool filled = false);
void triangle(Picture& img, int x1, int y1, int x2, int y2, int x3, int y3, unsigned char r, unsigned char g, unsigned char b, bool filled = false);
void arc(Picture& img, int cx, int cy, int radius, int start_deg, int end_deg, unsigned char r, unsigned char g, unsigned char b);
void shape(Picture& img, const int xs[], const int ys[], int count, unsigned char r, unsigned char g, unsigned char b, bool closed = true);
void text(Picture& img, int x, int y, const std::string& str, unsigned char r, unsigned char g, unsigned char b, int pixel_scale = 2);

// Color adjustments and numeric input helper
void tint(Picture& img, int dr, int dg, int db);
void grey(Picture& img);
void red(Picture& img);
int read_number(const std::string& prompt_label, int default_val, int min_val, int max_val);

#endif // PICTURE_H