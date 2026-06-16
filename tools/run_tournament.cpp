#include "ai/SelfPlayTrainer.h"
#include "ai/NeuralEvaluator.h"
#include "ai/HeuristicEvaulator.h"
#include <iostream>
#include <iomanip>

int main() {
    const int NUM_GAMES = 100;
    const std::string MODEL_PATH = "data/models/model6n-on-5n.net";

    auto neural = std::make_unique<NeuralEvaluator>(MODEL_PATH);
    auto heuristic = std::make_unique<HeuristicEvaulator>();

    if (!neural->isReady()) {
        std::cerr << "ERROR: Cannot load model\n";
        return 1;
    }

    SelfPlayTrainer trainer;

    int neuralWins = 0, heuristicWins = 0, draws = 0;

    std::cout << "Tournament: Neural vs Heuristic (" << NUM_GAMES << " games)\n";

    for (int i = 0; i < NUM_GAMES; ++i) {
        int winner;
        if (i % 2 == 0) {
            winner = trainer.playOneGame(neural.get(), heuristic.get());
        }
        else {
            winner = trainer.playOneGame(heuristic.get(), neural.get());
            if (winner != -1) winner = 1 - winner;  
        }

        if (winner == 0) neuralWins++;
        else if (winner == 1) heuristicWins++;
        else draws++;

        if ((i + 1) % 10 == 0) {
            std::cout << "Progress: " << (i + 1) << "/" << NUM_GAMES << "\r" << std::flush;
        }
    }

    std::cout << "\n\n========================================\n";
    std::cout << "RESULTS:\n";
    std::cout << "Neural wins:  " << neuralWins << " (" << (100.0 * neuralWins / NUM_GAMES) << "%)\n";
    std::cout << "Heuristic wins: " << heuristicWins << " (" << (100.0 * heuristicWins / NUM_GAMES) << "%)\n";
    std::cout << "Draws: " << draws << " (" << (100.0 * draws / NUM_GAMES) << "%)\n";
    std::cout << "========================================\n";

    return 0;
}