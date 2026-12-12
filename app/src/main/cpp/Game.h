#pragma once
#include "Raster.h"
#include "Player.h"
#include "Level.h"
#include "Editor.h"
#include <string>

enum class AppState {
    MENU,
    PLAY,
    EDITOR
};

class Game {
public:
    void init(int screenW, int screenH, const std::string& levelFilePath);
    void resize(int screenW, int screenH);
    void onTouchDown(float x, float y);
    void onTouchUp(float x, float y);
    void onTouchMove(float x, float y, float dx);
    void update();
    void draw(Canvas& canvas);

private:
    AppState state = AppState::MENU;

    int screenW = 0, screenH = 0;
    float groundY = 0, ceilingY = 0, unit = 0;

    Player player;
    Level playLevel;
    Editor editor;
    std::string levelPath;

    float cameraX = 0;
    float scrollSpeed = 0;
    float distance = 0;
    float bestDistance = 0;
    bool dead = false;
    bool playingCustomLevel = false;
    bool touchHeld = false;

    // editor drag tracking
    bool draggingForScroll = false;
    float dragStartX = 0;
    float dragAccum = 0;

    void startPlay(bool useCustomLevel);
    void updatePlay();
    void drawPlay(Canvas& canvas);
    void drawMenu(Canvas& canvas);
    void drawEditor(Canvas& canvas);
    void handleMenuTouch(float x, float y);
    void handleEditorTouch(float x, float y);

    void collideAndMove();
    void die();
};
