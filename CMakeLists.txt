cmake_minimum_required(VERSION 4.4)
project(blackjack)

set(CMAKE_CXX_STANDARD 26)

# raylib (do wersji graficznej) jest pobierany z GitHuba automatycznie przy pierwszej konfiguracji CMake
include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# jeden program - po uruchomieniu pyta, czy grać w konsoli czy w wersji graficznej
add_executable(blackjack main.cpp gui.cpp blackjack.h gui.h)
target_link_libraries(blackjack PRIVATE raylib)
target_compile_definitions(blackjack PRIVATE ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets")
