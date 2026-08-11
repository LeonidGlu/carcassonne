#include "ai/SelfPlayTrainer.h"
#include "ai/NeuralEvaluator.h"
#include "ai/HeuristicEvaulator.h"
#include "ai/MCTSEvaluator.h"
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
    std::cout << "  --neural <model>     Use neural network (model file)\n";
    std::cout << "  --mcts <model>       Use MCTS with neural network (model file)\n";
    std::cout << "  --mcts-sim <N>       Number of MCTS simulations (default: 50)\n";
    std::cout << "  --threads <N>        Number of threads (default: auto = all cores)\n";
    std::cout << "  --help               Show this help\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << programName << " 1000\n";
    std::cout << "  " << programName << " --neural model.net 5000\n";
    std::cout << "  " << programName << " --mcts model.net --threads 4 1000\n";
}

int main(int argc, char* argv[]) {
    int numGames = 100;
    bool clean = false;
    std::string neuralModel = "";
    bool useMCTS = false;
    int mctsSimulations = 50;
    int numThreads = 0;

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
        else if (strcmp(argv[i], "--mcts") == 0) {
            useMCTS = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                neuralModel = argv[++i];
            }
            else {
                std::cerr << "ERROR: --mcts requires a model file\n";
                printUsage(argv[0]);
                return 1;
            }
        }
        else if (strcmp(argv[i], "--mcts-sim") == 0) {
            if (i + 1 < argc) {
                mctsSimulations = std::stoi(argv[++i]);
            }
            else {
                std::cerr << "ERROR: --mcts-sim requires a number\n";
                printUsage(argv[0]);
                return 1;
            }
        }
        else if (strcmp(argv[i], "--threads") == 0) {
            if (i + 1 < argc) {
                numThreads = std::stoi(argv[++i]);
            }
            else {
                std::cerr << "ERROR: --threads requires a number\n";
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

    std::cout << "Number of games: " << numGames << "\n";
    if (numThreads > 0) {
        std::cout << "Threads: " << numThreads << "\n";
    }
    else {
        std::cout << "Threads: auto (all cores)\n";
    }

    std::unique_ptr<SelfPlayTrainer> trainer;

    if (neuralModel.empty()) {
        std::cout << "Strategy: Heuristic (baseline)\n";
        trainer = std::make_unique<SelfPlayTrainer>();
    }
    else if (useMCTS) {
        std::cout << "Strategy: MCTS with Neural Network\n";
        std::cout << "Model file: " << neuralModel << "\n";
        std::cout << "MCTS simulations: " << mctsSimulations << "\n";

        auto trainerPtr = std::make_unique<NeuralTrainer>();
        if (!trainerPtr->loadNetwork(neuralModel)) {
            std::cerr << "ERROR: Failed to load neural model from " << neuralModel << "\n";
            return 1;
        }

        auto extractor = std::make_unique<FeatureExtractor>();
        PlacementValidator validator;

        auto mctsEval = std::make_unique<MCTSEvaluator>(
            std::move(trainerPtr),
            extractor.get(),
            validator,
            mctsSimulations
        );

        trainer = std::make_unique<SelfPlayTrainer>(std::move(mctsEval));
    }
    else {
        std::cout << "Strategy: Neural Network\n";
        std::cout << "Model file: " << neuralModel << "\n";

        auto neuralEval = std::make_unique<NeuralEvaluator>(neuralModel);
        if (!neuralEval->isReady()) {
            std::cerr << "ERROR: Failed to load neural model from " << neuralModel << "\n";
            return 1;
        }
        trainer = std::make_unique<SelfPlayTrainer>(std::move(neuralEval));
    }

    std::cout << "\nStarting generation...\n";

    auto start = std::chrono::high_resolution_clock::now();

    trainer->train(numGames, false, numThreads);
    std::cout << "[DEBUG] train() finished\n";

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    std::string filename;
    if (neuralModel.empty()) {
        filename = "data/datasets/dataset_heuristic_" + std::to_string(numGames) + "games.bin";
    }
    else {
        std::string modelName = neuralModel;
        size_t lastSlash = modelName.find_last_of("/\\");
        if (lastSlash != std::string::npos) {
            modelName = modelName.substr(lastSlash + 1);
        }
        size_t lastDot = modelName.find_last_of('.');
        if (lastDot != std::string::npos) {
            modelName = modelName.substr(0, lastDot);
        }
        if (useMCTS) {
            filename = "data/datasets/dataset_mcts_" + modelName + "_" + std::to_string(numGames) + "games.bin";
        }
        else {
            filename = "data/datasets/dataset_neural_" + modelName + "_" + std::to_string(numGames) + "games.bin";
        }
    }

    trainer->saveBuffer(filename);
    std::cout << "[DEBUG] saveBuffer() finished\n";

    std::cout << "\n========================================\n";
    std::cout << "Generation completed!\n";
    std::cout << "Games played: " << numGames << "\n";
    std::cout << "Total experiences: " << trainer->getBuffer().size() << "\n";
    std::cout << "Time taken: " << duration.count() << " seconds\n";
    std::cout << "Saved to: " << filename << "\n";

    std::ofstream log("data/logs/training_log.txt", std::ios::app);
    log << "Strategy: " << (neuralModel.empty() ? "heuristic" :
        useMCTS ? ("mcts(" + neuralModel + ", sim=" + std::to_string(mctsSimulations) + ")") :
        ("neural(" + neuralModel + ")"))
        << ", Threads: " << (numThreads > 0 ? std::to_string(numThreads) : "auto")
        << ", Games: " << numGames
        << ", Experiences: " << trainer->getBuffer().size()
        << ", Time: " << duration.count() << "s\n";

    return 0;
}