#include "Raster.h"
#include <algorithm>
#include <cmath>
#include <cstring>

void Canvas::setPixel(int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    pixels[y * stride + x] = color;
}

void Canvas::clear(uint32_t color) {
    for (int y = 0; y < height; y++) {
        uint32_t* row = pixels + y * stride;
        for (int x = 0; x < width; x++) row[x] = color;
    }
}

void Canvas::fillRect(float x0, float y0, float x1, float y1, uint32_t color) {
    int ix0 = std::max(0, (int) std::floor(std::min(x0, x1)));
    int iy0 = std::max(0, (int) std::floor(std::min(y0, y1)));
    int ix1 = std::min(width, (int) std::ceil(std::max(x0, x1)));
    int iy1 = std::min(height, (int) std::ceil(std::max(y0, y1)));
    for (int y = iy0; y < iy1; y++) {
        uint32_t* row = pixels + y * stride;
        for (int x = ix0; x < ix1; x++) row[x] = color;
    }
}

void Canvas::drawRectOutline(float x0, float y0, float x1, float y1, float t, uint32_t color) {
    fillRect(x0, y0, x1, y0 + t, color);
    fillRect(x0, y1 - t, x1, y1, color);
    fillRect(x0, y0, x0 + t, y1, color);
    fillRect(x1 - t, y0, x1, y1, color);
}

void Canvas::fillRectRotated(float cx, float cy, float halfW, float halfH, float angleDeg, uint32_t color) {
    float rad = angleDeg * (float) M_PI / 180.0f;
    float c = std::cos(rad), s = std::sin(rad);

    float cornersX[4] = {-halfW, halfW, halfW, -halfW};
    float cornersY[4] = {-halfH, -halfH, halfH, halfH};
    float px[4], py[4];
    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    for (int i = 0; i < 4; i++) {
        float rx = cornersX[i] * c - cornersY[i] * s;
        float ry = cornersX[i] * s + cornersY[i] * c;
        px[i] = cx + rx;
        py[i] = cy + ry;
        minX = std::min(minX, px[i]);
        maxX = std::max(maxX, px[i]);
        minY = std::min(minY, py[i]);
        maxY = std::max(maxY, py[i]);
    }

    int ix0 = std::max(0, (int) std::floor(minX));
    int iy0 = std::max(0, (int) std::floor(minY));
    int ix1 = std::min(width, (int) std::ceil(maxX));
    int iy1 = std::min(height, (int) std::ceil(maxY));

    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            // transform point back into unrotated local space
            float dx = (x + 0.5f) - cx;
            float dy = (y + 0.5f) - cy;
            float lx = dx * c + dy * s;
            float ly = -dx * s + dy * c;
            if (lx >= -halfW && lx <= halfW && ly >= -halfH && ly <= halfH) {
                setPixel(x, y, color);
            }
        }
    }
}

static float edge(float ax, float ay, float bx, float by, float px, float py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

void Canvas::fillTriangle(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t color) {
    int ix0 = std::max(0, (int) std::floor(std::min({x0, x1, x2})));
    int iy0 = std::max(0, (int) std::floor(std::min({y0, y1, y2})));
    int ix1 = std::min(width, (int) std::ceil(std::max({x0, x1, x2})));
    int iy1 = std::min(height, (int) std::ceil(std::max({y0, y1, y2})));

    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float e0 = edge(x0, y0, x1, y1, px, py);
            float e1 = edge(x1, y1, x2, y2, px, py);
            float e2 = edge(x2, y2, x0, y0, px, py);
            bool neg = (e0 < 0) || (e1 < 0) || (e2 < 0);
            bool pos = (e0 > 0) || (e1 > 0) || (e2 > 0);
            if (!(neg && pos)) {
                setPixel(x, y, color);
            }
        }
    }
}

void Canvas::fillCircle(float cx, float cy, float r, uint32_t color) {
    int ix0 = std::max(0, (int) std::floor(cx - r));
    int iy0 = std::max(0, (int) std::floor(cy - r));
    int ix1 = std::min(width, (int) std::ceil(cx + r));
    int iy1 = std::min(height, (int) std::ceil(cy + r));
    float r2 = r * r;
    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float dx = (x + 0.5f) - cx;
            float dy = (y + 0.5f) - cy;
            if (dx * dx + dy * dy <= r2) setPixel(x, y, color);
        }
    }
}

// 7-segment layout bits per digit: top, topLeft, topRight, mid, botLeft, botRight, bottom
static const uint8_t DIGIT_SEGMENTS[10] = {
        0b1110111, // 0
        0b0100100, // 1
        0b1011101, // 2
        0b1101101, // 3
        0b0101110, // 4
        0b1101011, // 5
        0b1111011, // 6
        0b0100101, // 7
        0b1111111, // 8
        0b1101111  // 9
};

static void drawDigit(Canvas& c, float x, float y, float w, float h, int d, uint32_t color) {
    if (d < 0 || d > 9) return;
    uint8_t seg = DIGIT_SEGMENTS[d];
    float t = w * 0.22f; // segment thickness
    float midY = y + h / 2.0f;

    bool top      = seg & 0b1000000;
    bool topLeft  = seg & 0b0100000;
    bool topRight = seg & 0b0010000;
    bool mid      = seg & 0b0001000;
    bool botLeft  = seg & 0b0000100;
    bool botRight = seg & 0b0000010;
    bool bottom   = seg & 0b0000001;

    if (top)      c.fillRect(x, y, x + w, y + t, color);
    if (topLeft)  c.fillRect(x, y, x + t, midY, color);
    if (topRight) c.fillRect(x + w - t, y, x + w, midY, color);
    if (mid)      c.fillRect(x, midY - t / 2.0f, x + w, midY + t / 2.0f, color);
    if (botLeft)  c.fillRect(x, midY, x + t, y + h, color);
    if (botRight) c.fillRect(x + w - t, midY, x + w, y + h, color);
    if (bottom)   c.fillRect(x, y + h - t, x + w, y + h, color);
}

void Canvas::drawNumber(float x, float y, float digitW, float digitH, int value, uint32_t color) {
    if (value < 0) value = 0;
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", value);
    float cx = x;
    for (int i = 0; buf[i] != '\0'; i++) {
        int d = buf[i] - '0';
        drawDigit(*this, cx, y, digitW, digitH, d, color);
        cx += digitW * 1.35f;
    }
}
