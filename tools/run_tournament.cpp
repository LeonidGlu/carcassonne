#include "ai/SelfPlayTrainer.h"
#include "ai/NeuralEvaluator.h"
#include "ai/HeuristicEvaulator.h"
#include "ai/MCTSEvaluator.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <memory>
#include <string>

void printUsage() {
    std::cout << "Usage: tournament.exe [mode] [num_games]\n\n";
    std::cout << "Modes:\n";
    std::cout << "  1  Neural vs Heuristic\n";
    std::cout << "  2  MCTS vs Heuristic\n";
    std::cout << "  3  Neural vs MCTS\n";
    std::cout << "  4  MCTS vs MCTS\n";
    std::cout << "\nExample: tournament.exe 2 100\n";
}

int main(int argc, char* argv[]) {
    int mode = 1;
    int NUM_GAMES = 100;

    if (argc >= 2) {
        mode = std::stoi(argv[1]);
    }
    if (argc >= 3) {
        NUM_GAMES = std::stoi(argv[2]);
    }

    const std::string MODEL_PATH = "data/models/model1-on-3b.net";

    auto neural = std::make_unique<NeuralEvaluator>(MODEL_PATH);
    if (!neural->isReady()) {
        std::cerr << "ERROR: Cannot load model from " << MODEL_PATH << "\n";
        return 1;
    }

    auto heuristic = std::make_unique<HeuristicEvaulator>();


    PlacementValidator validator;
    FeatureExtractor extractor;

    auto mctsTrainer = std::make_unique<NeuralTrainer>();
    if (!mctsTrainer->loadNetwork(MODEL_PATH)) {
        std::cerr << "ERROR: Cannot load model for MCTS\n";
        return 1;
    }

    auto mcts = std::make_unique<MCTSEvaluator>(
        std::move(mctsTrainer),
        &extractor,
        validator,
        100
    );

    SelfPlayTrainer trainer;

    std::cout << "========================================\n";
    std::cout << "          TOURNAMENT MODE " << mode << "\n";
    std::cout << "========================================\n\n";

    int wins1 = 0, wins2 = 0, draws = 0;
    std::string name1, name2;

    IEvaluator* player1 = nullptr;
    IEvaluator* player2 = nullptr;

    switch (mode) {
    case 1: {
        name1 = "Neural";
        name2 = "Heuristic";
        player1 = neural.get();
        player2 = heuristic.get();
        break;
    }
    case 2: {
        name1 = "MCTS (100 sim)";
        name2 = "Heuristic";
        player1 = mcts.get();
        player2 = heuristic.get();
        break;
    }
    case 3: {
        name1 = "Neural";
        name2 = "MCTS (100 sim)";
        player1 = neural.get();
        player2 = mcts.get();
        break;
    }
    case 4: {
        name1 = "MCTS (100 sim)";
        name2 = "MCTS (100 sim)";
        player1 = mcts.get();
        player2 = mcts.get();
        break;
    }
    default: {
        std::cerr << "Invalid mode! Use 1-4.\n";
        printUsage();
        return 1;
    }
    }

    if (!player1 || !player2) {
        std::cerr << "ERROR: Failed to create players\n";
        return 1;
    }

    std::cout << "Tournament: " << name1 << " vs " << name2 << " (" << NUM_GAMES << " games)\n";

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < NUM_GAMES; ++i) {
        int winner;
        if (i % 2 == 0) {
            winner = trainer.playOneGame(player1, player2);
        }
        else {
            winner = trainer.playOneGame(player2, player1);
            if (winner != -1) winner = 1 - winner;
        }

        if (winner == 0) wins1++;
        else if (winner == 1) wins2++;
        else draws++;

        if ((i + 1) % 10 == 0) {
            std::cout << "Progress: " << (i + 1) << "/" << NUM_GAMES << "\r" << std::flush;
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    std::cout << "\n\n========================================\n";
    std::cout << "RESULTS:\n";
    std::cout << name1 << " wins:  " << wins1 << " (" << std::fixed << std::setprecision(1)
        << (100.0 * wins1 / NUM_GAMES) << "%)\n";
    std::cout << name2 << " wins: " << wins2 << " (" << std::fixed << std::setprecision(1)
        << (100.0 * wins2 / NUM_GAMES) << "%)\n";
    std::cout << "Draws: " << draws << " (" << std::fixed << std::setprecision(1)
        << (100.0 * draws / NUM_GAMES) << "%)\n";
    std::cout << "Time: " << duration.count() << "s\n";
    std::cout << "========================================\n";

    return 0;
}