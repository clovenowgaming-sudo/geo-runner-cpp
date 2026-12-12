#include "Level.h"
#include <fstream>
#include <sstream>

void Level::clear() {
    obstacles.clear();
}

void Level::generateDefault(float groundY, float unit) {
    obstacles.clear();
    float x = unit * 14.0f;
    float ceilingY = groundY - unit * 5.5f;
    int pattern = 0;

    while (x < unit * 420.0f) {
        switch (pattern % 7) {
            case 0:
                obstacles.emplace_back(OBST_SPIKE, x, groundY, unit);
                x += unit * 4.5f;
                break;
            case 1:
                obstacles.emplace_back(OBST_BLOCK, x, groundY - unit, unit);
                x += unit * 5.0f;
                break;
            case 2:
                obstacles.emplace_back(OBST_SPIKE, x, groundY, unit);
                obstacles.emplace_back(OBST_SPIKE, x + unit * 1.1f, groundY, unit);
                x += unit * 6.0f;
                break;
            case 3:
                // short wave corridor segment: enter wave, dodge a couple of
                // floating hazards, then switch back to cube.
                obstacles.emplace_back(OBST_PORTAL_WAVE, x, 0, unit);
                x += unit * 2.0f;
                obstacles.emplace_back(OBST_SPIKE, x, groundY - unit * 1.5f, unit * 0.9f);
                x += unit * 3.0f;
                obstacles.emplace_back(OBST_SPIKE, x, ceilingY + unit * 2.0f, unit * 0.9f);
                x += unit * 3.0f;
                obstacles.emplace_back(OBST_PORTAL_CUBE, x, 0, unit);
                x += unit * 3.0f;
                break;
            case 4:
                obstacles.emplace_back(OBST_ORB, x, groundY - unit * 2.2f, unit * 0.7f);
                x += unit * 3.0f;
                obstacles.emplace_back(OBST_SPIKE, x, groundY, unit);
                x += unit * 4.5f;
                break;
            case 5:
                obstacles.emplace_back(OBST_BLOCK, x, groundY - unit, unit);
                obstacles.emplace_back(OBST_BLOCK, x, groundY - unit * 2, unit);
                x += unit * 5.5f;
                break;
            default:
                obstacles.emplace_back(OBST_SPIKE, x, groundY, unit);
                x += unit * 3.0f;
                obstacles.emplace_back(OBST_BLOCK, x, groundY - unit, unit);
                x += unit * 5.0f;
                break;
        }
        pattern++;
    }
}

bool Level::saveToFile(const std::string& path, float cellSize) const {
    std::ofstream out(path);
    if (!out.is_open()) return false;
    for (const auto& o : obstacles) {
        out << o.type << " "
            << (o.x / cellSize) << " "
            << (o.y / cellSize) << " "
            << (o.size / cellSize) << "\n";
    }
    return true;
}

bool Level::loadFromFile(const std::string& path, float groundY, float cellSize) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    obstacles.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        int type;
        float xu, yu, su;
        if (!(iss >> type >> xu >> yu >> su)) continue;
        obstacles.emplace_back(type, xu * cellSize, yu * cellSize, su * cellSize);
    }
    return true;
}
