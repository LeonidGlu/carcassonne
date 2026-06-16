#include "ai/SelfPlayTrainer.h"
#include "ai/NeuralEvaluator.h"
#include "ai/HeuristicEvaulator.h"
#include <iostream>
#include <chrono>
#include <fstream>
#include <string>
#include <cstring>
#include <memory>

#ifdef __MINGW32__
#include <experimental/filesystem>
namespace fs = std::experimental::filesystem;
#else
#include <filesystem>
namespace fs = std::filesystem;
#endif

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options] [numGames]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --clean              Clear old datasets before generation\n";
    std::cout << "  --neural <model>     Use neural network (model file) instead of heuristic\n";
    std::cout << "  --help               Show this help\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << programName << " 1000                      # 1000 games with heuristic\n";
    std::cout << "  " << programName << " --neural model.net 5000   # 5000 games with neural network\n";
    std::cout << "  " << programName << " --clean --neural model2.net 10000\n";
}

int main(int argc, char* argv[]) {
    int numGames = 100;
    bool clean = false;
    std::string neuralModel = "";

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--clean") == 0) {
            clean = true;
        }
        else if (strcmp(argv[i], "--neural") == 0) {
            if (i + 1 < argc) {
                neuralModel = argv[++i];
            }
            else {
                std::cerr << "ERROR: --neural requires a model file\n";
                printUsage(argv[0]);
                return 1;
            }
        }
        else if (strcmp(argv[i], "--help") == 0) {
            printUsage(argv[0]);
            return 0;
        }
        else {
            numGames = std::stoi(argv[i]);
        }
    }

    // Создаем директории
    fs::create_directories("data/datasets");
    fs::create_directories("data/models");
    fs::create_directories("data/logs");

    // Очистка старых данных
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

    std::cout << "Number of games: " << numGames << "\n";

    // Создаем SelfPlayTrainer с нужной стратегией
    std::unique_ptr<SelfPlayTrainer> trainer;

    if (neuralModel.empty()) {
        std::cout << "Strategy: Heuristic (baseline)\n";
        trainer = std::make_unique<SelfPlayTrainer>();  // по умолчанию эвристика
    }
    else {
        std::cout << "Strategy: Neural Network\n";
        std::cout << "Model file: " << neuralModel << "\n";

        auto neuralEval = std::make_unique<NeuralEvaluator>(neuralModel);
        if (!neuralEval->isReady()) {
            std::cerr << "ERROR: Failed to load neural model from " << neuralModel << "\n";
            std::cerr << "Make sure the file exists and is a valid FANN network.\n";
            return 1;
        }
        trainer = std::make_unique<SelfPlayTrainer>(std::move(neuralEval));
    }

    std::cout << "\nStarting generation...\n";

    auto start = std::chrono::high_resolution_clock::now();

    trainer->train(numGames, false);
    std::cout << "[DEBUG] train() finished\n";

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    // Формируем имя файла с учетом стратегии
    std::string filename;
    if (neuralModel.empty()) {
        filename = "data/datasets/dataset_heuristic_" + std::to_string(numGames) + "games.bin";
    }
    else {
        // Извлекаем имя модели без пути и расширения
        std::string modelName = neuralModel;
        size_t lastSlash = modelName.find_last_of("/\\");
        if (lastSlash != std::string::npos) {
            modelName = modelName.substr(lastSlash + 1);
        }
        size_t lastDot = modelName.find_last_of('.');
        if (lastDot != std::string::npos) {
            modelName = modelName.substr(0, lastDot);
        }
        filename = "data/datasets/dataset_neural_" + modelName + "_" + std::to_string(numGames) + "games.bin";
    }

    trainer->saveBuffer(filename);
    std::cout << "[DEBUG] saveBuffer() finished\n";

    std::cout << "\n========================================\n";
    std::cout << "Generation completed!\n";
    std::cout << "Games played: " << numGames << "\n";
    std::cout << "Total experiences: " << trainer->getBuffer().size() << "\n";
    std::cout << "Time taken: " << duration.count() << " seconds\n";
    std::cout << "Saved to: " << filename << "\n";

    // Логирование
    std::ofstream log("data/logs/training_log.txt", std::ios::app);
    log << "Strategy: " << (neuralModel.empty() ? "heuristic" : ("neural(" + neuralModel + ")"))
        << ", Games: " << numGames
        << ", Experiences: " << trainer->getBuffer().size()
        << ", Time: " << duration.count() << "s\n";

    return 0;
}