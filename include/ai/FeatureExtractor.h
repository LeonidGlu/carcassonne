#pragma once
#include "core/GameState.h"
#include "ai/GameStateSnapshot.h"
#include "game/Player.h"
#include "game/Deck.h"
#include <vector>

class FeatureExtractor {
public:
	static constexpr int FEATURE_COUNT = 128;

	std::vector<float> extract(const GameState& state, const std::vector<Player>& players, int playerIndex, const Deck& deck) const;
	std::vector<float> extractFromSnapshot(const GameStateSnapshot& snapshot, const std::vector<Player>& players, int playerIndex, const Deck& deck) const;
	std::vector<float> extractAfterMove(const GameStateSnapshot& snapshot, const std::vector<Player>& players, int playerIndex, const Deck& deck, const Tile& tile, const Move& move, Board* outBoard = nullptr, RegionManager* outRM = nullptr) const;
	std::vector<float> extractFromBoardAndRM(const Board& board, const RegionManager& rm, const std::vector<Player>& players, int playerIndex, const Deck& deck) const;

private:
	void addGlobalFeature(const Board& board, const Deck& deck, std::vector<float>& out) const;
	void addPlayerFeature(const std::vector<Player>& players, int playerIndex, std::vector<float>& out) const;
	void addBoardFeature(const Board& board, std::vector<float>& out) const;
	void addRegionFeature(const Board& board, const RegionManager& rm, int playerIndex, std::vector<float>& out) const;
	
	float normalize(int value, int max) const;
	float normalize(float value, float max) const;
	float normalizeScore(int score, int maxScore = 200) const;

};