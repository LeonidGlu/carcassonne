#include "game/Game.h"
#include <iostream>

int main() {
    std::cout << "========================================\n";
    std::cout << "          CARCASSONNE\n";
    std::cout << "========================================\n\n";

    std::cout << "Select game mode:\n";
    std::cout << "[1] Human vs Human\n";
    std::cout << "[2] Human vs Neural AI\n";
    std::cout << "[3] Human vs Heuristic AI\n";
    std::cout << "[4] Neural AI vs Heuristic AI\n";
    std::cout << "[5] Human vs MCTS AI\n";
    std::cout << "[6] MCTS AI vs Heuristic AI\n";
    std::cout << "Your choice: ";

    int mode;
    std::cin >> mode;

    try {
        switch (mode) {
        case 1: {
            Game game(2);
            game.run();
            break;
        }
        case 2: {
            Game game(2);
            game.setPlayerType(1, PlayerType::NeuralAI);
            game.loadNeuralModel("data/models/model6n-on-5n.net");
            game.run();
            break;
        }
        case 3: {
            Game game(2);
            game.setPlayerType(1, PlayerType::HeuristicAI);
            game.run();
            break;
        }
        case 4: {
            Game game(2);
            game.setPlayerType(0, PlayerType::NeuralAI);
            game.setPlayerType(1, PlayerType::HeuristicAI);
            game.loadNeuralModel("data/models/model6n-on-5n.net");
            game.run();
            break;
        }
        case 5: {
            Game game(2);
            game.setPlayerType(1, PlayerType::MCTSAI);
            game.loadNeuralModel("data/models/model6n-on-5n.net");
            game.run();
            break;
        }
        case 6: {
            Game game(2);
            game.setPlayerType(0, PlayerType::MCTSAI);
            game.setPlayerType(1, PlayerType::HeuristicAI);
            game.loadNeuralModel("data/models/model6n-on-5n.net");
            game.run();
            break;
        }
        default:
            std::cout << "Invalid choice!\n";
            return 1;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}