#pragma once
#include "core/GameState.h"
#include "game/Deck.h"
#include "game/Player.h"
#include "ai/FeatureExtractor.h"
#include "ai/ExperienceBuffer.h"
#include "ai/GameStateSnapshot.h"
#include "ai/AIMove.h"
#include <random>

class SelfPlayTrainer {
public:
    SelfPlayTrainer();

    void train(int numGames, bool saveEvery = false);

    const ExperienceBuffer& getBuffer() const;

    void saveBuffer(const std::string& filename) const;
    void loadBuffer(const std::string& filename);

private:
    struct GameRecord {
        std::vector<std::vector<float>> states;
        std::vector<int> players;
        int winner;
    };

    GameRecord playOneGame();
    void markRewards(GameRecord& record);

    FeatureExtractor extractor;
    ExperienceBuffer buffer;
    mutable std::mt19937 rng;
};