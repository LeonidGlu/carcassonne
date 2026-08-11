#pragma once
#include "core/GameState.h"
#include "game/Deck.h"
#include "game/Player.h"
#include "ai/FeatureExtractor.h"
#include "ai/ExperienceBuffer.h"
#include "ai/GameStateSnapshot.h"
#include "ai/AIMove.h"
#include "ai/IEvaluator.h"
#include "ai/NeuralEvaluator.h"
#include "ai/MCTSEvaluator.h"
#include <random>
#include <atomic>
#include <thread>
#include <mutex>

class SelfPlayTrainer {
public:
    SelfPlayTrainer();
    explicit SelfPlayTrainer(std::unique_ptr<IEvaluator> evaluator);

    void train(int numGames, bool saveEvery = false, int numThreads = 0);

    const ExperienceBuffer& getBuffer() const;

    void saveBuffer(const std::string& filename) const;
    void loadBuffer(const std::string& filename);

    void setEvaluator(std::unique_ptr<IEvaluator> evaluator);

    int playOneGame(IEvaluator* player1, IEvaluator* player2);

private:
    struct GameRecord {
        std::vector<std::vector<float>> states;
        std::vector<int> players;
        std::vector<float> immediateRewards;
        std::vector<int> finalScores;
        int winner;
    };

    GameRecord playOneGame(IEvaluator* eval, std::mt19937& localRng);
    void markRewards(GameRecord& record, ExperienceBuffer& localBuffer);

    FeatureExtractor extractor;
    ExperienceBuffer buffer;
    std::mutex bufferMutex;
    mutable std::mt19937 rng;

    std::unique_ptr<IEvaluator> evaluator;
    const float EPSILON = 0.2f;
};