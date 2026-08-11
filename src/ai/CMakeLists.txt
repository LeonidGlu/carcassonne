find_package(Threads REQUIRED)

add_library(ai
    GameStateSnapshot.cpp
    HeuristicEvaluator.cpp
    FeatureExtractor.cpp
    ExperienceBuffer.cpp
    SelfPlayTrainer.cpp
    NeuralTrainer.cpp
    NeuralEvaluator.cpp
    MCTSWithNN.cpp 
    MCTSEvaluator.cpp)

target_include_directories(ai
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${FANN_INCLUDE}
)

target_link_libraries(ai
    PUBLIC
        core
        game
        meeple
        ${FANN_LIB}
        Threads::Threads
)