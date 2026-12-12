#include "Editor.h"
#include <cmath>

void Editor::init(float groundY, float unit) {
    groundYRef = groundY;
    unitRef = unit;
    scrollX = 0;
    if (level.obstacles.empty()) {
        // start from a blank canvas; user builds it themselves
    }
}

void Editor::scroll(float dx) {
    scrollX += dx;
    if (scrollX < 0) scrollX = 0;
}

void Editor::handleGridTap(float tapX, float tapY, float groundY, float unit) {
    float worldX = tapX + scrollX;
    int col = (int) std::floor(worldX / unit);
    int row = (int) std::floor(tapY / unit); // row 0 = top of screen

    float cellX = col * unit;
    float cellTop = row * unit;

    // check if a cell already has an object near this spot -> remove it
    for (size_t i = 0; i < level.obstacles.size(); i++) {
        Obstacle& o = level.obstacles[i];
        bool sameColumn = std::fabs(o.x - cellX) < unit * 0.5f;
        bool sameRow;
        if (o.type == OBST_PORTAL_WAVE || o.type == OBST_PORTAL_CUBE) {
            sameRow = true; // portals span full height, any row tap hits them
        } else if (o.type == OBST_SPIKE) {
            sameRow = std::fabs((o.y - o.size) - cellTop) < unit * 0.5f;
        } else {
            sameRow = std::fabs(o.y - cellTop) < unit * 0.5f;
        }
        if (sameColumn && sameRow) {
            level.obstacles.erase(level.obstacles.begin() + (long) i);
            return; // tap on occupied cell = remove (classic editor toggle)
        }
    }

    if (deleteMode) return; // nothing there to delete, done

    switch (selectedTool) {
        case OBST_SPIKE:
            level.obstacles.emplace_back(OBST_SPIKE, cellX, cellTop + unit, unit);
            break;
        case OBST_BLOCK:
            level.obstacles.emplace_back(OBST_BLOCK, cellX, cellTop, unit);
            break;
        case OBST_ORB:
            level.obstacles.emplace_back(OBST_ORB, cellX, cellTop, unit * 0.7f);
            break;
        case OBST_PORTAL_WAVE:
            level.obstacles.emplace_back(OBST_PORTAL_WAVE, cellX, 0, unit);
            break;
        case OBST_PORTAL_CUBE:
            level.obstacles.emplace_back(OBST_PORTAL_CUBE, cellX, 0, unit);
            break;
        default:
            break;
    }
}

bool Editor::save(const std::string& path, float unit) const {
    return level.saveToFile(path, unit);
}

bool Editor::load(const std::string& path, float groundY, float unit) {
    return level.loadFromFile(path, groundY, unit);
}
