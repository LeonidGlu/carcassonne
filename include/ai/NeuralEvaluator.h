#pragma once
#include "ai/IEvaluator.h"
#include "ai/NeuralTrainer.h"
#include "ai/FeatureExtractor.h"
#include "ai/GameStateSnapshot.h"
#include "game/Player.h"
#include "game/Deck.h"

class NeuralEvaluator : public IEvaluator {
public:
	explicit NeuralEvaluator(const std::string& modelFile);
	explicit NeuralEvaluator(std::unique_ptr<NeuralTrainer> existingTrainer, const std::string& modelFile);

	MoveEvalution evalute(const GameStateSnapshot& snapshot, const Tile& tile, const Move& move, int playerIndex) override;
	std::string getName() const override;
	std::unique_ptr<IEvaluator> clone() const override;

	NeuralTrainer& getTrainer();
	const NeuralTrainer& getTrainer() const;
	FeatureExtractor& getExtractor();
	const FeatureExtractor& getExtractor() const;
	
	bool isReady() const;

	void setContext(const std::vector<Player>& players, const Deck& deck);

private:
	std::unique_ptr<NeuralTrainer> trainer;
	FeatureExtractor extractor;
	std::string modelFile;
	const std::vector<Player>* players = nullptr;
	const Deck* deck = nullptr;

	struct MoveAnalysis {
		std::vector<float> features;
		float immediateScore = 0.0f;
	};

	MoveAnalysis analizeMove(const GameStateSnapshot& snapshot, const Tile& tile, const Move& move, int playerIndex) const;

    void chooseMeepleSegment(const GameStateSnapshot& snapshot, const Tile& rotatedTile, Position pos, int playerIndex, MoveEvalution& eval) const;
    float scoreMeepleSegment(const GameStateSnapshot& snapshot, const Tile& rotatedTile, const Segment& seg, Position pos, int playerIndex) const;

};