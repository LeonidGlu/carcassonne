#pragma once
#include "ai/IEvaluator.h"
#include "ai/MCTSWithNN.h"
#include "ai/NeuralTrainer.h"
#include "ai/FeatureExtractor.h"
#include "core/PlacementValidator.h"
#include <memory>

class MCTSEvaluator : public IEvaluator {
public:
    MCTSEvaluator(std::unique_ptr<NeuralTrainer> trainer, FeatureExtractor* extractor, const PlacementValidator& validator, int simulations = 100);

    void setContext(const Board& board, const RegionManager& rm, const std::vector<Player>& players, const Deck& deck, int currentPlayer);

    MoveEvalution evalute(const GameStateSnapshot& snapshot, const Tile& tile, const Move& move, int playerIndex) override;
    std::string getName() const override;
    std::unique_ptr<IEvaluator> clone() const override;

    AIMove search(const Board& board, const RegionManager& rm, const Tile& tile, const std::vector<Player>& players, const Deck& deck, int playerIndex);

private:
    std::unique_ptr<NeuralTrainer> trainer;
    MCTSWithNN mcts;
    const Board* board = nullptr;
    const RegionManager* rm = nullptr;
    const std::vector<Player>* players = nullptr;
    const Deck* deck = nullptr;
    int currentPlayer = 0;
};