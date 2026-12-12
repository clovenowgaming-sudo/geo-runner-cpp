#include "Player.h"
#include <cmath>
#include <algorithm>

void Player::reset(float startX, float startY, float sizeUnit) {
    x = startX;
    y = startY;
    size = sizeUnit;
    velY = 0;
    onGround = true;
    rotation = 0;
    holding = false;
    mode = PlayerMode::CUBE;
}

void Player::jump() {
    if (mode == PlayerMode::CUBE && onGround) {
        velY = JUMP_VELOCITY;
        onGround = false;
    }
}

void Player::setHolding(bool h) {
    holding = h;
}

void Player::update(float groundY, float ceilingY, float unit) {
    if (mode == PlayerMode::CUBE) {
        velY += GRAVITY;
        if (velY > MAX_FALL_SPEED) velY = MAX_FALL_SPEED;
        y += velY;

        if (!onGround) {
            rotation = std::fmod(rotation + ROTATE_SPEED, 360.0f);
        }

        if (y + size >= groundY) {
            y = groundY - size;
            velY = 0;
            if (!onGround) {
                rotation = std::round(rotation / 90.0f) * 90.0f;
                rotation = std::fmod(rotation, 360.0f);
            }
            onGround = true;
        }
    } else { // WAVE
        float speed = WAVE_SPEED * (unit / 90.0f);
        y += holding ? -speed : speed;
        rotation = holding ? -28.0f : 28.0f;

        if (y <= ceilingY) {
            y = ceilingY;
        }
        if (y + size >= groundY) {
            y = groundY - size;
        }
        onGround = false;
    }
}
