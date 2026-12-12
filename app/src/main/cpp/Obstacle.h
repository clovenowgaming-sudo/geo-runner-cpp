#pragma once

enum ObstacleType {
    OBST_SPIKE = 0,
    OBST_BLOCK = 1,
    OBST_ORB = 2,
    OBST_PORTAL_WAVE = 3,
    OBST_PORTAL_CUBE = 4
};

struct Obstacle {
    int type;
    float x;
    float y;    // meaning depends on type (see Level/Game for placement convention)
    float size;
    bool used = false; // orb already triggered this pass

    Obstacle(int t, float px, float py, float s) : type(t), x(px), y(py), size(s) {}
};
