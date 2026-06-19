#pragma once
#include "ai/MCTSNode.h"
#include "ai/NeuralTrainer.h"
#include "ai/FeatureExtractor.h"
#include "ai/GameStateSnapshot.h"
#include "core/PlacementValidator.h"
#include "core/ScoreCalculator.h"
#include "core/MoveGenerator.h"
#include "game/Deck.h"
#include "game/Player.h"
#include <limits>
#include <iostream>
#include <random>
#include <memory>

class MCTSWithNN {
public:
	MCTSWithNN(NeuralTrainer* trainer, FeatureExtractor* extractor, const PlacementValidator& validator, int simulations = 100, int tileSamples = 5);

	Move search(const Board& board, const RegionManager& rm, const Tile& currentTile, const std::vector<Player>& players, const Deck& deck, int playerIndex);

private:
	NeuralTrainer* trainer;
	FeatureExtractor* extractor;
	PlacementValidator validator;
	int simulations;
	std::mt19937 rng;

	const Deck* simDeck = nullptr;

	MCTSNode* select(MCTSNode* root);
	void expand(MCTSNode* node);
	void backpropagate(MCTSNode* node, float value);

	bool isTerminal(const MCTSNode* node) const;
	float ucb(MCTSNode* node, float c = 1.4f) const;
	Tile sampleTile(bool riverPhase);
	float neuralEvaluate(const Board& board, const RegionManager& rm, const std::vector<Player>& players, int playerIndex, const Deck& deck);
	float finalScoreEvaluate(MCTSNode* node);
	void creditClosedRegions(MCTSNode* node, Position pos);

};  