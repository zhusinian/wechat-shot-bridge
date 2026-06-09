cmake_minimum_required(VERSION 3.20)

project(wechat_shot_bridge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

add_executable(wechat-shot-bridge
    src/bridge.cpp
    src/injector.cpp
    src/wechat_process.cpp
)

target_include_directories(wechat-shot-bridge PRIVATE src)

add_library(wechat_shot_helper SHARED
    helper/wechat_hook.cpp
)

target_link_libraries(wechat_shot_helper PRIVATE pthread dl)
