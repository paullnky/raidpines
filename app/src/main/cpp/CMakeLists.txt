cmake_minimum_required(VERSION 3.22.1)
project(raidpines CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -ffast-math -fno-exceptions -Wall -Wno-misleading-indentation -Wno-unused-variable")

# NativeActivity-Hilfsbibliothek aus dem NDK
add_library(native_app_glue STATIC ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC ${ANDROID_NDK}/sources/android/native_app_glue)

add_library(raidpines SHARED
    android_main.cpp
    game.cpp game_world.cpp game_ui.cpp
    world.cpp scene.cpp models.cpp render.cpp
    items.cpp ui.cpp audio.cpp perf.cpp net.cpp game_net.cpp)

# ANativeActivity_onCreate muss exportiert bleiben
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

target_link_libraries(raidpines native_app_glue android log EGL GLESv3 OpenSLES m)
