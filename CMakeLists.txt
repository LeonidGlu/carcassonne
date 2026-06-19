cmake_minimum_required (VERSION 3.16)

project(Carcassonne VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_DEBUG "Enable debug output" OFF)

if(ENABLE_DEBUG)
    add_compile_definitions(DEBUG_MODE)
    message(STATUS "Debug mode: ON")
else()
    message(STATUS "Debug mode: OFF")
endif()

set(FANN_INCLUDE "C:/msys64/mingw64/include")
set(FANN_LIB "C:/msys64/mingw64/lib/libfann.dll.a")

message(STATUS "FANN include: ${FANN_INCLUDE}")
message(STATUS "FANN lib: ${FANN_LIB}")

add_subdirectory(src/core)
add_subdirectory(src/graph)
add_subdirectory(src/game)
add_subdirectory(src/render)
add_subdirectory(src/tiles)
add_subdirectory(src/meeple)
add_subdirectory(src/ai)

add_executable(Carcassonne
    tools/main.cpp
 "include/ai/MCTSWithNN.h")
target_include_directories(Carcassonne
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${FANN_INCLUDE}
)
target_link_libraries(Carcassonne
    PRIVATE
        core
        game
        tiles
        graph
        render
        meeple
        ai
        ${FANN_LIB}
)

add_executable(generate_dataset
    tools/train_dataset.cpp
 "include/ai/MCTSWithNN.h")
target_link_libraries(generate_dataset
    PRIVATE
        core
        game
        tiles
        graph
        render
        meeple
        ai
        stdc++fs
)

add_executable(neural_trainer
    tools/train_neural.cpp
 "include/ai/MCTSWithNN.h")
target_include_directories(neural_trainer
    PRIVATE
        ${FANN_INCLUDE}
)
target_link_libraries(neural_trainer
    PRIVATE
        core
        game
        tiles
        graph
        render
        meeple
        ai
        ${FANN_LIB}
        stdc++fs
)

add_executable(tournament 
    tools/run_tournament.cpp
 "include/ai/MCTSWithNN.h")
target_include_directories(tournament
    PRIVATE
        ${FANN_INCLUDE}
)
target_link_libraries(tournament
    PRIVATE
        core
        game
        tiles
        graph
        render
        meeple
        ai
        ${FANN_LIB}
        stdc++fs
)

add_executable(merge_datasets 
    tools/merge_datasets.cpp
 "include/ai/MCTSWithNN.h")
target_include_directories(merge_datasets
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(merge_datasets
    ai
    game
    core
)

