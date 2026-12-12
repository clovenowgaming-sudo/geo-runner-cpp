cmake_minimum_required(VERSION 3.22.1)
project(georunnercpp LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# native_app_glue is bundled with the NDK itself, no external download needed.
set(APP_GLUE_DIR ${ANDROID_NDK}/sources/android/native_app_glue)

add_library(native_app_glue STATIC ${APP_GLUE_DIR}/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC ${APP_GLUE_DIR})

add_library(main SHARED
    src/main/cpp/main.cpp
    src/main/cpp/Raster.cpp
    src/main/cpp/Player.cpp
    src/main/cpp/Obstacle.cpp
    src/main/cpp/Level.cpp
    src/main/cpp/Editor.cpp
    src/main/cpp/Game.cpp
)

target_include_directories(main PRIVATE src/main/cpp)

# Required so the linker keeps the glue's entry point.
target_link_options(main PRIVATE "-u" "ANativeActivity_onCreate")

target_link_libraries(main
    native_app_glue
    android
    log
)
