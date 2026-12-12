#include <android_native_app_glue.h>
#include <android/log.h>
#include <android/native_window.h>
#include <string>
#include "Game.h"

#define LOG_TAG "GeoRunnerCpp"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

struct EngineState {
    android_app* app = nullptr;
    Game game;
    bool initialized = false;
    bool hasFocus = false;

    float lastTouchX = 0, lastTouchY = 0;
    bool touchDown = false;
};

static std::string internalPath(android_app* app, const char* filename) {
    std::string path = app->activity->internalDataPath ? app->activity->internalDataPath : "/data/local/tmp";
    path += "/";
    path += filename;
    return path;
}

static void drawFrame(EngineState* engine) {
    if (!engine->app->window) return;

    ANativeWindow_Buffer buffer;
    if (ANativeWindow_lock(engine->app->window, &buffer, nullptr) < 0) {
        return;
    }

    Canvas canvas;
    canvas.pixels = (uint32_t*) buffer.bits;
    canvas.width = buffer.width;
    canvas.height = buffer.height;
    canvas.stride = buffer.stride;

    engine->game.update();
    engine->game.draw(canvas);

    ANativeWindow_unlockAndPost(engine->app->window);
}

static int32_t handleInput(android_app* app, AInputEvent* event) {
    auto* engine = (EngineState*) app->userData;
    if (AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) return 0;

    int action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
    float x = AMotionEvent_getX(event, 0);
    float y = AMotionEvent_getY(event, 0);

    switch (action) {
        case AMOTION_EVENT_ACTION_DOWN:
            engine->touchDown = true;
            engine->lastTouchX = x;
            engine->lastTouchY = y;
            engine->game.onTouchDown(x, y);
            break;
        case AMOTION_EVENT_ACTION_MOVE: {
            float dx = x - engine->lastTouchX;
            engine->game.onTouchMove(x, y, dx);
            engine->lastTouchX = x;
            engine->lastTouchY = y;
            break;
        }
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_CANCEL:
            engine->touchDown = false;
            engine->game.onTouchUp(x, y);
            break;
        default:
            break;
    }
    return 1;
}

static void handleCmd(android_app* app, int32_t cmd) {
    auto* engine = (EngineState*) app->userData;

    switch (cmd) {
        case APP_CMD_INIT_WINDOW: {
            if (app->window != nullptr) {
                int32_t w = ANativeWindow_getWidth(app->window);
                int32_t h = ANativeWindow_getHeight(app->window);

                // Render at a capped internal resolution for performance;
                // the compositor scales it up to fill the real screen.
                const int32_t targetW = 960;
                int32_t targetH = (int32_t) ((int64_t) targetW * h / (w > 0 ? w : 1));
                if (targetH < 1) targetH = 1;

                ANativeWindow_setBuffersGeometry(app->window, targetW, targetH, WINDOW_FORMAT_RGBA_8888);

                if (!engine->initialized) {
                    engine->game.init(targetW, targetH, internalPath(app, "level.txt"));
                    engine->initialized = true;
                } else {
                    engine->game.resize(targetW, targetH);
                }
                drawFrame(engine);
            }
            break;
        }
        case APP_CMD_TERM_WINDOW:
            break;
        case APP_CMD_GAINED_FOCUS:
            engine->hasFocus = true;
            break;
        case APP_CMD_LOST_FOCUS:
            engine->hasFocus = false;
            break;
        default:
            break;
    }
}

void android_main(android_app* app) {
    EngineState engine;
    engine.app = app;
    app->userData = &engine;
    app->onAppCmd = handleCmd;
    app->onInputEvent = handleInput;

    while (!app->destroyRequested) {
        int events;
        android_poll_source* source;

        int timeoutMs = engine.initialized ? 0 : -1;
        while (ALooper_pollOnce(timeoutMs, nullptr, &events, (void**) &source) >= 0) {
            if (source != nullptr) {
                source->process(app, source);
            }
            if (app->destroyRequested) break;
        }

        if (engine.initialized && app->window != nullptr) {
            drawFrame(&engine);
        }
    }
}
