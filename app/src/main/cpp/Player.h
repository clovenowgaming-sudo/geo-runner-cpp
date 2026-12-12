#pragma once

enum class PlayerMode {
    CUBE,
    WAVE
};

class Player {
public:
    float x = 0, y = 0;
    float size = 0;
    float velY = 0;
    bool onGround = true;
    float rotation = 0;
    PlayerMode mode = PlayerMode::CUBE;

    static constexpr float GRAVITY = 0.62f;
    static constexpr float JUMP_VELOCITY = -12.3f;
    static constexpr float MAX_FALL_SPEED = 15.0f;
    static constexpr float ROTATE_SPEED = 6.5f;
    static constexpr float WAVE_SPEED = 6.4f; // diagonal px/frame scaled by unit externally

    void reset(float startX, float startY, float sizeUnit);
    void jump();          // cube mode tap
    void setHolding(bool holding); // wave mode: true while finger down
    void update(float groundY, float ceilingY, float unit);

    float bottom() const { return y + size; }
    float top() const { return y; }
    float left() const { return x; }
    float right() const { return x + size; }

private:
    bool holding = false;
};
