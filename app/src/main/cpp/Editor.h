#pragma once
#include "Level.h"
#include <string>

// Grid-based level editor: a horizontally scrolling grid where tapping a
// cell places (or removes) the currently selected object. A bottom
// toolbar lets the user switch tools, scroll, save, load, and jump into
// a test-play of the level being edited.
class Editor {
public:
    Level level;
    float scrollX = 0;
    int selectedTool = OBST_BLOCK; // default tool
    bool deleteMode = false;

    // Called once when the editor opens.
    void init(float groundY, float unit);

    // Handles a tap at screen coordinates (already excluding toolbar area).
    // groundY/unit/screenW define the grid; returns true if it consumed the tap.
    void handleGridTap(float tapX, float tapY, float groundY, float unit);

    void scroll(float dx);

    bool save(const std::string& path, float unit) const;
    bool load(const std::string& path, float groundY, float unit);

private:
    float groundYRef = 0;
    float unitRef = 0;
};
