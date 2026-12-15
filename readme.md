CS26B Paint Project

Name: Adullah shahab
Roll Number: 26074
Deadline: 16 December 2026

About
I made a paint program in c++ for this project. The window, mouse and keyboard come from helper files and i wrote the rest in picture.h, edits.cpp and paint.cpp.

How to run it
On windows i open w64devkit and run:
g++ paint.cpp edits.cpp helper.cpp -o paint_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./paint_app.exe

Controls
left mouse drag: draw freehand
right click: draw red circle
1 2 3 4: change pen colour
n: clear screen
u: undo last thing
l: draw line to mouse
b: box outline at mouse
f: filled box at mouse
c: circle at mouse
t: triangle at mouse
a: arc at mouse
p: shape at mouse
x: write text at mouse
r: red filter
g: grey filter
i: tint filter
m: mirror left right
v: mirror up down
k: border outside
e: frame inside
z: crop center
[ and ]: smaller or bigger
h: stretch to 640x480
o: load sample.bmp
s: save output.bmp
q: quit

What works
loading and saving 24 bit bmp files
all drawing tools, filters, resize, crop, border, frame, mirror and text
undo and colour keys

Problems
some letters and symbols do not draw in text and sometimes if u press keys too fast it runs more than once.