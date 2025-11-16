cmake_minimum_required(VERSION 3.15)
project(ChessEngine LANGUAGES CXX)

find_package(raylib REQUIRED) 

set(CMAKE_CXX_STANDARD 20)

add_executable(${PROJECT_NAME} src/main.cpp src/board.cpp src/chess.cpp src/movegen.cpp src/movelist.cpp src/ai.cpp src/zobrist.cpp)

target_link_libraries(${PROJECT_NAME} raylib)