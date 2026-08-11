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
	MCTSWithNN(NeuralTrainer* trainer, FeatureExtractor* extractor, const PlacementValidator& validator, int simulations = 100);

	AIMove search(const Board& board, const RegionManager& rm, const Tile& currentTile, const std::vector<Player>& players, const Deck& deck, int playerIndex);

	NeuralTrainer* getTrainer() const;
	FeatureExtractor* getExtractor() const;
	const PlacementValidator& getValidator() const;
	int getSimulations() const;

private:
	NeuralTrainer* trainer;
	FeatureExtractor* extractor;
	PlacementValidator validator;
	int simulations;
	std::mt19937 rng;

	int tileSamples = 5;

	const Deck* simDeck = nullptr;

	MCTSNode* select(MCTSNode* root);
	void expand(MCTSNode* node);
	void backpropagate(MCTSNode* node, float value);

	bool isTerminal(const MCTSNode* node) const;
	float ucb(MCTSNode* node, float c = 2.0f) const;
	Tile sampleTile(bool riverPhase);
	float neuralEvaluate(const Board& board, const RegionManager& rm, const std::vector<Player>& players, int playerIndex, const Deck& deck);
	float finalScoreEvaluate(MCTSNode* node);
	void creditClosedRegions(MCTSNode* node, Position pos);

	void placeMeepleGreedy(MCTSNode* node, Position pos, int placingPlayer);
	float scoreMeepleSegment(const MCTSNode* node, const Segment& seg, Position pos) const;

	float evaluateChanceNode(MCTSNode* node);

};  