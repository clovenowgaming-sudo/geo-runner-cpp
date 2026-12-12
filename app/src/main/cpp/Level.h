#pragma once
#include <vector>
#include <string>
#include "Obstacle.h"

// A level is just a flat list of obstacles placed on a conceptual grid.
// Grid convention: gridX * cellSize = world x; gridY counts cells up
// from the ground (0 = sitting on the ground). Wave corridors use the
// same grid but gridY is measured from a fixed ceiling line instead.
class Level {
public:
    std::vector<Obstacle> obstacles;

    void generateDefault(float groundY, float cellSize);
    bool saveToFile(const std::string& path, float cellSize) const;
    bool loadFromFile(const std::string& path, float groundY, float cellSize);
    void clear();
};
