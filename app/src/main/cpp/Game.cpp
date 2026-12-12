#include "Game.h"
#include <cmath>
#include <algorithm>

void Game::init(int sw, int sh, const std::string& levelFilePath) {
    screenW = sw;
    screenH = sh;
    levelPath = levelFilePath;
    groundY = screenH * 0.82f;
    ceilingY = screenH * 0.18f;
    unit = screenH * 0.10f;
    state = AppState::MENU;
    editor.init(groundY, unit);
}

void Game::resize(int sw, int sh) {
    screenW = sw;
    screenH = sh;
    groundY = screenH * 0.82f;
    ceilingY = screenH * 0.18f;
    unit = screenH * 0.10f;
}

void Game::startPlay(bool useCustomLevel) {
    player.reset(screenW * 0.20f, groundY - unit, unit);
    if (useCustomLevel) {
        playLevel.loadFromFile(levelPath, groundY, unit);
        if (playLevel.obstacles.empty()) {
            playLevel.generateDefault(groundY, unit);
        }
    } else {
        playLevel.generateDefault(groundY, unit);
    }
    playingCustomLevel = useCustomLevel;
    cameraX = 0;
    scrollSpeed = unit * 0.95f;
    distance = 0;
    dead = false;
    state = AppState::PLAY;
}

void Game::onTouchDown(float x, float y) {
    touchHeld = true;
    switch (state) {
        case AppState::MENU:
            handleMenuTouch(x, y);
            break;
        case AppState::PLAY:
            if (dead) {
                startPlay(playingCustomLevel);
            } else {
                player.jump();
                player.setHolding(true);
            }
            break;
        case AppState::EDITOR:
            draggingForScroll = false;
            dragStartX = x;
            dragAccum = 0;
            handleEditorTouch(x, y);
            break;
    }
}

void Game::onTouchMove(float x, float y, float dx) {
    if (state == AppState::EDITOR) {
        dragAccum += std::fabs(dx);
        if (dragAccum > unit * 0.4f) {
            draggingForScroll = true;
            editor.scroll(-dx);
        }
    }
}

void Game::onTouchUp(float x, float y) {
    touchHeld = false;
    if (state == AppState::PLAY) {
        player.setHolding(false);
    }
}

// ---- MENU ----

void Game::handleMenuTouch(float x, float y) {
    float btnW = screenW * 0.32f, btnH = screenH * 0.18f;
    float cy = screenH * 0.5f;

    float playBtnX = screenW * 0.18f;
    float editBtnX = screenW * 0.82f - btnW;

    if (x >= playBtnX && x <= playBtnX + btnW && y >= cy - btnH / 2 && y <= cy + btnH / 2) {
        startPlay(false);
    } else if (x >= editBtnX && x <= editBtnX + btnW && y >= cy - btnH / 2 && y <= cy + btnH / 2) {
        editor.init(groundY, unit);
        editor.load(levelPath, groundY, unit);
        state = AppState::EDITOR;
    }
}

void Game::drawMenu(Canvas& canvas) {
    canvas.clear(rgba(18, 18, 36));
    float btnW = screenW * 0.32f, btnH = screenH * 0.18f;
    float cy = screenH * 0.5f;

    float playBtnX = screenW * 0.18f;
    float editBtnX = screenW * 0.82f - btnW;

    canvas.fillRect(playBtnX, cy - btnH / 2, playBtnX + btnW, cy + btnH / 2, rgba(250, 200, 20));
    canvas.drawRectOutline(playBtnX, cy - btnH / 2, playBtnX + btnW, cy + btnH / 2, unit * 0.05f, rgba(30, 30, 30));
    canvas.fillTriangle(playBtnX + btnW * 0.38f, cy - btnH * 0.22f,
                         playBtnX + btnW * 0.38f, cy + btnH * 0.22f,
                         playBtnX + btnW * 0.68f, cy, rgba(30, 30, 30));

    canvas.fillRect(editBtnX, cy - btnH / 2, editBtnX + btnW, cy + btnH / 2, rgba(60, 90, 220));
    canvas.drawRectOutline(editBtnX, cy - btnH / 2, editBtnX + btnW, cy + btnH / 2, unit * 0.05f, rgba(30, 30, 30));
    canvas.fillRect(editBtnX + btnW * 0.35f, cy - btnH * 0.05f, editBtnX + btnW * 0.65f, cy + btnH * 0.05f, rgba(240, 240, 240));
    canvas.fillRect(editBtnX + btnW * 0.47f, cy - btnH * 0.2f, editBtnX + btnW * 0.53f, cy + btnH * 0.2f, rgba(240, 240, 240));
}

// ---- PLAY ----

void Game::die() {
    dead = true;
}

void Game::updatePlay() {
    if (dead) return;

    cameraX += scrollSpeed;
    distance += scrollSpeed;
    if (distance > bestDistance) bestDistance = distance;

    player.x = screenW * 0.20f + cameraX;
    player.update(groundY, ceilingY, unit);

    if (player.mode == PlayerMode::WAVE) {
        if (player.top() <= ceilingY + 1 || player.bottom() >= groundY - 1) {
            // graze along the edges is allowed (clamped), only real obstacles kill
        }
    }

    collideAndMove();
}

void Game::collideAndMove() {
    for (auto& o : playLevel.obstacles) {
        float ox = o.x;
        if (o.type != OBST_PORTAL_WAVE && o.type != OBST_PORTAL_CUBE) {
            if (ox < cameraX - unit * 2 || ox > cameraX + screenW + unit * 2) continue;
        }

        switch (o.type) {
            case OBST_SPIKE: {
                float pad = o.size * 0.28f;
                float sx0 = ox + pad, sx1 = ox + o.size - pad;
                float sy0 = o.y - o.size + pad, sy1 = o.y;
                bool hit = sx0 < player.right() && sx1 > player.left() &&
                           sy0 < player.bottom() && sy1 > player.top();
                if (hit) die();
                break;
            }
            case OBST_BLOCK: {
                bool hit = ox < player.right() && ox + o.size > player.left() &&
                           o.y < player.bottom() && o.y + o.size > player.top();
                if (hit) {
                    if (player.mode == PlayerMode::CUBE) {
                        bool landingOnTop = player.velY >= 0 &&
                                             (player.bottom() - player.velY) <= o.y + 1;
                        if (landingOnTop) {
                            player.y = o.y - player.size;
                            player.velY = 0;
                            player.onGround = true;
                            player.rotation = std::fmod(std::round(player.rotation / 90.0f) * 90.0f, 360.0f);
                        } else {
                            die();
                        }
                    } else {
                        die();
                    }
                }
                break;
            }
            case OBST_ORB: {
                if (!o.used) {
                    float cx = ox + o.size / 2.0f;
                    float cy = o.y + o.size / 2.0f;
                    float pcx = player.x + player.size / 2.0f;
                    float pcy = player.y + player.size / 2.0f;
                    float dx = cx - pcx, dy = cy - pcy;
                    if (std::sqrt(dx * dx + dy * dy) < o.size * 1.3f) {
                        if (touchHeld) {
                            player.velY = Player::JUMP_VELOCITY * 0.95f;
                            player.onGround = false;
                            o.used = true;
                        }
                    }
                }
                break;
            }
            case OBST_PORTAL_WAVE: {
                bool crossed = cameraX + screenW * 0.20f >= ox && player.mode != PlayerMode::WAVE;
                if (crossed && ox >= cameraX - unit && ox <= cameraX + screenW) {
                    player.mode = PlayerMode::WAVE;
                    player.rotation = 0;
                }
                break;
            }
            case OBST_PORTAL_CUBE: {
                bool crossed = cameraX + screenW * 0.20f >= ox && player.mode != PlayerMode::CUBE;
                if (crossed && ox >= cameraX - unit && ox <= cameraX + screenW) {
                    player.mode = PlayerMode::CUBE;
                    player.onGround = (player.bottom() >= groundY - 1);
                }
                break;
            }
            default:
                break;
        }
    }
}

void Game::drawPlay(Canvas& canvas) {
    canvas.clear(rgba(18, 18, 36));

    // decorative parallax background triangles (original pattern)
    float bgOffset = std::fmod(cameraX * 0.3f, unit * 4.0f);
    for (float bx = -bgOffset; bx < screenW + unit * 4; bx += unit * 4.0f) {
        canvas.fillTriangle(bx, groundY,
                             bx + unit * 1.5f, groundY - unit * 2.2f,
                             bx + unit * 3.0f, groundY,
                             rgba(28, 28, 54));
    }

    // ceiling line (only meaningful visually during wave sections, drawn always as a thin guide)
    canvas.fillRect(0, ceilingY - unit * 0.12f, (float) screenW, ceilingY, rgba(40, 40, 70));

    // ground
    canvas.fillRect(0, groundY, (float) screenW, (float) screenH, rgba(10, 200, 170));
    float checkerOffset = std::fmod(cameraX, unit * 2.0f);
    for (float cx = -checkerOffset; cx < screenW + unit * 2; cx += unit * 2.0f) {
        canvas.fillRect(cx, groundY, cx + unit, groundY + unit * 0.18f, rgba(8, 160, 140));
    }

    for (const auto& o : playLevel.obstacles) {
        float ox = o.x - cameraX;
        bool isPortal = (o.type == OBST_PORTAL_WAVE || o.type == OBST_PORTAL_CUBE);
        if (!isPortal && (ox < -unit * 2 || ox > screenW + unit * 2)) continue;
        if (isPortal && (ox < -unit * 2 || ox > screenW + unit * 2)) continue;

        switch (o.type) {
            case OBST_SPIKE:
                canvas.fillTriangle(ox, o.y, ox + o.size / 2.0f, o.y - o.size, ox + o.size, o.y, rgba(230, 40, 60));
                break;
            case OBST_BLOCK:
                canvas.fillRect(ox, o.y, ox + o.size, o.y + o.size, rgba(60, 90, 220));
                canvas.drawRectOutline(ox, o.y, ox + o.size, o.y + o.size, unit * 0.05f, rgba(30, 50, 150));
                break;
            case OBST_ORB:
                canvas.fillCircle(ox + o.size / 2.0f, o.y + o.size / 2.0f, o.size / 2.0f,
                                   o.used ? rgba(90, 90, 90) : rgba(250, 210, 40));
                break;
            case OBST_PORTAL_WAVE:
                canvas.fillRect(ox, ceilingY, ox + unit * 0.35f, groundY, rgba(0, 200, 255, 180));
                break;
            case OBST_PORTAL_CUBE:
                canvas.fillRect(ox, ceilingY, ox + unit * 0.35f, groundY, rgba(255, 180, 0, 180));
                break;
        }
    }

    // player
    float pcx = player.x - cameraX + player.size / 2.0f;
    float pcy = player.y + player.size / 2.0f;
    if (player.mode == PlayerMode::CUBE) {
        canvas.fillRectRotated(pcx, pcy, player.size / 2.0f, player.size / 2.0f, player.rotation, rgba(250, 200, 20));
        canvas.fillRectRotated(pcx, pcy, player.size * 0.28f, player.size * 0.28f, player.rotation, rgba(255, 255, 255));
    } else {
        // wave mode: small diamond, tilted toward travel direction
        canvas.fillRectRotated(pcx, pcy, player.size * 0.45f, player.size * 0.18f, player.rotation, rgba(0, 220, 255));
    }

    // HUD
    canvas.drawNumber(unit * 0.3f, unit * 0.15f, unit * 0.22f, unit * 0.38f, (int) (distance / unit), rgba(255, 255, 255));
    canvas.drawNumber(unit * 0.3f, unit * 0.65f, unit * 0.16f, unit * 0.28f, (int) (bestDistance / unit), rgba(200, 200, 200));

    if (dead) {
        canvas.fillRect(0, 0, (float) screenW, (float) screenH, rgba(0, 0, 0, 170));
        float cx = screenW / 2.0f, cy = screenH / 2.0f;
        canvas.fillRectRotated(cx, cy, unit * 0.6f, unit * 0.6f, 45, rgba(230, 40, 60));
        canvas.drawNumber(cx + unit, cy - unit * 0.2f, unit * 0.2f, unit * 0.4f, (int) (distance / unit), rgba(255, 255, 255));
    }
}

// ---- EDITOR ----
// Bottom toolbar, left-to-right: Spike, Block, Orb, Wave portal, Cube
// portal, Delete, Save, Play-test, Back-to-menu. Tapping the grid above
// the toolbar places/removes the selected object (GD-editor style).

static float toolbarH(float unit) { return unit * 1.6f; }

void Game::handleEditorTouch(float x, float y) {
    float barH = toolbarH(unit);
    float barY = screenH - barH;

    if (y >= barY) {
        int slot = (int) (x / (screenW / 9.0f));
        switch (slot) {
            case 0: editor.selectedTool = OBST_SPIKE; editor.deleteMode = false; break;
            case 1: editor.selectedTool = OBST_BLOCK; editor.deleteMode = false; break;
            case 2: editor.selectedTool = OBST_ORB; editor.deleteMode = false; break;
            case 3: editor.selectedTool = OBST_PORTAL_WAVE; editor.deleteMode = false; break;
            case 4: editor.selectedTool = OBST_PORTAL_CUBE; editor.deleteMode = false; break;
            case 5: editor.deleteMode = true; break;
            case 6: editor.save(levelPath, unit); break;
            case 7: {
                playLevel = editor.level;
                playingCustomLevel = true;
                startPlay(true);
                break;
            }
            case 8: state = AppState::MENU; break;
            default: break;
        }
        return;
    }

    if (!draggingForScroll) {
        editor.handleGridTap(x, y, groundY, unit);
    }
}

void Game::drawEditor(Canvas& canvas) {
    canvas.clear(rgba(22, 22, 40));

    // grid lines
    float startCol = std::floor(editor.scrollX / unit) * unit - editor.scrollX;
    for (float gx = startCol; gx < screenW; gx += unit) {
        canvas.fillRect(gx, 0, gx + unit * 0.02f, (float) screenH, rgba(40, 40, 60));
    }
    for (float gy = 0; gy < screenH; gy += unit) {
        canvas.fillRect(0, gy, (float) screenW, gy + unit * 0.02f, rgba(40, 40, 60));
    }

    canvas.fillRect(0, groundY, (float) screenW, (float) screenH, rgba(10, 160, 140, 90));
    canvas.fillRect(0, ceilingY - unit * 0.1f, (float) screenW, ceilingY, rgba(60, 60, 100));

    for (const auto& o : editor.level.obstacles) {
        float ox = o.x - editor.scrollX;
        if (ox < -unit * 2 || ox > screenW + unit * 2) continue;
        switch (o.type) {
            case OBST_SPIKE:
                canvas.fillTriangle(ox, o.y, ox + o.size / 2.0f, o.y - o.size, ox + o.size, o.y, rgba(230, 40, 60));
                break;
            case OBST_BLOCK:
                canvas.fillRect(ox, o.y, ox + o.size, o.y + o.size, rgba(60, 90, 220));
                break;
            case OBST_ORB:
                canvas.fillCircle(ox + o.size / 2.0f, o.y + o.size / 2.0f, o.size / 2.0f, rgba(250, 210, 40));
                break;
            case OBST_PORTAL_WAVE:
                canvas.fillRect(ox, ceilingY, ox + unit * 0.35f, groundY, rgba(0, 200, 255, 160));
                break;
            case OBST_PORTAL_CUBE:
                canvas.fillRect(ox, ceilingY, ox + unit * 0.35f, groundY, rgba(255, 180, 0, 160));
                break;
        }
    }

    // toolbar
    float barH = toolbarH(unit);
    float barY = screenH - barH;
    canvas.fillRect(0, barY, (float) screenW, (float) screenH, rgba(12, 12, 22));
    float slotW = screenW / 9.0f;

    uint32_t toolColors[5] = {
            rgba(230, 40, 60),   // spike
            rgba(60, 90, 220),   // block
            rgba(250, 210, 40),  // orb
            rgba(0, 200, 255),   // wave portal
            rgba(255, 180, 0)    // cube portal
    };
    int toolTypes[5] = {OBST_SPIKE, OBST_BLOCK, OBST_ORB, OBST_PORTAL_WAVE, OBST_PORTAL_CUBE};

    for (int i = 0; i < 5; i++) {
        float cx = slotW * i + slotW / 2.0f;
        float cy = barY + barH / 2.0f;
        bool selected = !editor.deleteMode && editor.selectedTool == toolTypes[i];
        if (selected) {
            canvas.drawRectOutline(slotW * i, barY, slotW * (i + 1), screenH, unit * 0.06f, rgba(255, 255, 255));
        }
        canvas.fillCircle(cx, cy, unit * 0.28f, toolColors[i]);
    }

    // delete slot
    {
        float cx = slotW * 5 + slotW / 2.0f, cy = barY + barH / 2.0f;
        if (editor.deleteMode) {
            canvas.drawRectOutline(slotW * 5, barY, slotW * 6, screenH, unit * 0.06f, rgba(255, 255, 255));
        }
        canvas.fillRect(cx - unit * 0.22f, cy - unit * 0.22f, cx + unit * 0.22f, cy + unit * 0.22f, rgba(200, 60, 60));
        canvas.fillRect(cx - unit * 0.16f, cy - unit * 0.05f, cx + unit * 0.16f, cy + unit * 0.05f, rgba(30, 30, 30));
    }
    // save slot (floppy-ish square with corner fold)
    {
        float cx = slotW * 6 + slotW / 2.0f, cy = barY + barH / 2.0f;
        canvas.fillRect(cx - unit * 0.24f, cy - unit * 0.24f, cx + unit * 0.24f, cy + unit * 0.24f, rgba(90, 220, 140));
        canvas.fillRect(cx - unit * 0.12f, cy - unit * 0.24f, cx + unit * 0.12f, cy - unit * 0.05f, rgba(30, 30, 30));
    }
    // play-test slot (triangle)
    {
        float cx = slotW * 7 + slotW / 2.0f, cy = barY + barH / 2.0f;
        canvas.fillTriangle(cx - unit * 0.2f, cy - unit * 0.25f, cx - unit * 0.2f, cy + unit * 0.25f, cx + unit * 0.25f, cy, rgba(240, 240, 240));
    }
    // back slot (left arrow)
    {
        float cx = slotW * 8 + slotW / 2.0f, cy = barY + barH / 2.0f;
        canvas.fillTriangle(cx + unit * 0.2f, cy - unit * 0.25f, cx + unit * 0.2f, cy + unit * 0.25f, cx - unit * 0.25f, cy, rgba(240, 240, 240));
    }
}

void Game::update() {
    switch (state) {
        case AppState::PLAY:
            updatePlay();
            break;
        default:
            break;
    }
}

void Game::draw(Canvas& canvas) {
    switch (state) {
        case AppState::MENU:
            drawMenu(canvas);
            break;
        case AppState::PLAY:
            drawPlay(canvas);
            break;
        case AppState::EDITOR:
            drawEditor(canvas);
            break;
    }
}
