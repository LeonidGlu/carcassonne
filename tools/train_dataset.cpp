#include "ai/SelfPlayTrainer.h"
#include <iostream>
#include <chrono>
#include <fstream>
#include <string>
#include <cstring>

#ifdef __MINGW32__
    #include <experimental/filesystem>
    namespace fs = std::experimental::filesystem;
#else
    #include <filesystem>
    namespace fs = std::filesystem;
#endif

int main(int argc, char* argv[]) {
    int numGames = 100;
    bool clean = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--clean") == 0) {
            clean = true;
        }
        else {
            numGames = std::stoi(argv[i]);
        }
    }


    fs::create_directories("data/datasets");
    fs::create_directories("data/models");
    fs::create_directories("data/logs");


    if (clean) {
        std::cout << "Cleaning old datasets...\n";
        for (const auto& entry : fs::directory_iterator("data/datasets")) {
            fs::remove(entry.path());
        }
        for (const auto& entry : fs::directory_iterator("data/logs")) {
            fs::remove(entry.path());
        }
        std::cout << "Clean complete.\n\n";
    }

    std::cout << "========================================\n";
    std::cout << "   Carcassonne AI - Dataset Generator   \n";
    std::cout << "========================================\n\n";

    std::cout << "How many games to play? " << numGames << "\n";

    auto start = std::chrono::high_resolution_clock::now();

    SelfPlayTrainer trainer;
    trainer.train(numGames, true);

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    std::string filename = "data/datasets/dataset_" + std::to_string(numGames) + "games.bin";
    trainer.saveBuffer(filename);

    std::cout << "\n========================================\n";
    std::cout << "Games played: " << numGames << "\n";
    std::cout << "Total experiences: " << trainer.getBuffer().size() << "\n";
    std::cout << "Time taken: " << duration.count() << " seconds\n";
    std::cout << "Saved to: " << filename << "\n";

    std::ofstream log("data/logs/training_log.txt", std::ios::app);
    log << "Games: " << numGames
        << ", Experiences: " << trainer.getBuffer().size()
        << ", Time: " << duration.count() << "s\n";

    return 0;
}