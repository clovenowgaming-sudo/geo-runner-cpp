#pragma once
#include <cstdint>
#include <android/native_window.h>

// Minimal software rasterizer drawing straight into an ANativeWindow_Buffer
// (RGBA_8888). Kept deliberately simple: filled rects, filled triangles,
// filled circles and a tiny blocky digit font (7-segment style, drawn with
// rectangles - no external font/asset needed).
struct Canvas {
    uint32_t* pixels = nullptr;
    int32_t width = 0;
    int32_t height = 0;
    int32_t stride = 0; // in pixels

    void setPixel(int x, int y, uint32_t color);
    void fillRect(float x0, float y0, float x1, float y1, uint32_t color);
    void fillRectRotated(float cx, float cy, float halfW, float halfH, float angleDeg, uint32_t color);
    void fillTriangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color);
    void fillCircle(float cx, float cy, float r, uint32_t color);
    void drawRectOutline(float x0, float y0, float x1, float y1, float thickness, uint32_t color);
    void clear(uint32_t color);

    // Draws digits only (0-9) using a blocky 7-segment style font.
    // x,y = top-left, digitW/digitH = size of each digit cell.
    void drawNumber(float x, float y, float digitW, float digitH, int value, uint32_t color);
};

inline uint32_t rgba(int r, int g, int b, int a = 255) {
    return ((uint32_t) a << 24) | ((uint32_t) b << 16) | ((uint32_t) g << 8) | (uint32_t) r;
}
