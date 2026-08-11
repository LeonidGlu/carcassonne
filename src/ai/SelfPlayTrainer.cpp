#include "ai/SelfPlayTrainer.h"
#include "ai/HeuristicEvaulator.h"
#include <iostream>
#include <fstream>

SelfPlayTrainer::SelfPlayTrainer() : buffer(4000000), rng(std::random_device{}()) {
    evaluator = std::make_unique<HeuristicEvaulator>();
}

SelfPlayTrainer::SelfPlayTrainer(std::unique_ptr<IEvaluator> eval) : buffer(4000000), rng(std::random_device{}()) {
    evaluator = std::move(eval);
}

void SelfPlayTrainer::setEvaluator(std::unique_ptr<IEvaluator> eval) {
    evaluator = std::move(eval);
}

SelfPlayTrainer::GameRecord SelfPlayTrainer::playOneGame(IEvaluator* eval, std::mt19937& localRng) {
    GameRecord record;
    GameState state;
    std::vector<Player> players;
    Deck deck;
    int currentPlayer = 0;
    const int numPlayers = 2;

    std::uniform_real_distribution<float> randomDist(0.0f, 1.0f);

    players.emplace_back("AI_Red");
    players.emplace_back("AI_Blue");

    if (!deck.isRiverEmpty()) {
        Tile startTile = TileFactory::createRiver("StartRiver");
        state.placeTile(startTile, { 0, 0 });
    }

    record.finalScores.resize(numPlayers, 0);

    while (!deck.isRiverEmpty()) {
        Tile tile = deck.drawRiver();

        GameStateSnapshot snapshot(state);
        const auto& moves = snapshot.getValidMoves(tile);

        if (moves.empty()) {
            currentPlayer = (currentPlayer + 1) % numPlayers;
            continue;
        }

        NeuralEvaluator* neural = dynamic_cast<NeuralEvaluator*>(eval);
        if (neural) {
            neural->setContext(players, deck);
        }

        AIMove bestAIMove(moves[0]);
        float bestScore = -99999.0f;
        float bestImmediate = 0.0f;

        if ((randomDist(localRng) < EPSILON) && moves.size() > 1) {
            std::uniform_int_distribution<int> moveIndexDist(0, static_cast<int>(moves.size()) - 1);
            int randomIndex = moveIndexDist(localRng);
            bestAIMove.move = moves[randomIndex];
            auto evalt = eval->evalute(snapshot, tile, bestAIMove.move, currentPlayer);
            bestImmediate = evalt.immediateReward;
            bestScore = evalt.score;
        }
        else {
            for (const auto& move : moves) {
                auto evalt = eval->evalute(snapshot, tile, move, currentPlayer);
                if (evalt.score > bestScore && evalt.isLegal) {
                    bestScore = evalt.score;
                    bestAIMove = evalt.aiMove;
                    bestImmediate = evalt.immediateReward;
                }
            }
        }

        record.immediateRewards.push_back(bestImmediate);

        Tile rotatedTile = tile;
        for (int i = 0; i < bestAIMove.move.rotation; ++i) {
            rotatedTile.rotate();
        }

        state.placeTile(rotatedTile, bestAIMove.move.pos);

        int nextPlayer = (currentPlayer + 1) % numPlayers;
        auto features = extractor.extract(state, players, nextPlayer, deck);
        record.states.push_back(features);
        record.players.push_back(nextPlayer);

        auto closedRegions = state.checkAndCloseRegions(bestAIMove.move.pos);
        for (const auto& region : closedRegions) {
            if (region.meeples.empty()) continue;

            std::unordered_map<int, int> meepleCount;
            for (const auto& meeple : region.meeples) {
                meepleCount[meeple.getPlayer()]++;
            }

            int maxCount = 0;
            for (const auto& pair : meepleCount) {
                maxCount = std::max(maxCount, pair.second);
            }
            for (const auto& pair : meepleCount) {
                if (pair.second == maxCount) {
                    players[pair.first].addScore(region.score);
                }
            }
            for (const auto& meeple : region.meeples) {
                players[meeple.getPlayer()].returnMeeple();
            }
        }

        currentPlayer = (currentPlayer + 1) % numPlayers;
    }

    while (!deck.isEmpty()) {
        Tile tile = deck.draw();

        GameStateSnapshot snapshot(state);
        const auto& moves = snapshot.getValidMoves(tile);

        if (moves.empty()) {
            currentPlayer = (currentPlayer + 1) % numPlayers;
            continue;
        }

        NeuralEvaluator* neural = dynamic_cast<NeuralEvaluator*>(eval);
        if (neural) {
            neural->setContext(players, deck);
        }
        AIMove bestAIMove(moves[0]);
        float bestScore = -99999.0f;
        float bestImmediate = 0.0f;

        if ((randomDist(localRng) < EPSILON) && moves.size() > 1) {
            std::uniform_int_distribution<int> moveIndexDist(0, static_cast<int>(moves.size()) - 1);
            int randomIndex = moveIndexDist(localRng);
            bestAIMove.move = moves[randomIndex];

            auto evalt = eval->evalute(snapshot, tile, bestAIMove.move, currentPlayer);
            bestImmediate = evalt.immediateReward;
            bestScore = evalt.score;
        }
        else {
            for (const auto& move : moves) {
                auto evalt = eval->evalute(snapshot, tile, move, currentPlayer);

                if (evalt.score > bestScore && evalt.isLegal) {
                    bestScore = evalt.score;
                    bestAIMove = evalt.aiMove;
                    bestImmediate = evalt.immediateReward;
                }
            }
        }

        record.immediateRewards.push_back(bestImmediate);

        Tile rotatedTile = tile;
        for (int i = 0; i < bestAIMove.move.rotation; ++i) {
            rotatedTile.rotate();
        }

        state.placeTile(rotatedTile, bestAIMove.move.pos);

        int nextPlayer = (currentPlayer + 1) % numPlayers;
        auto features = extractor.extract(state, players, nextPlayer, deck);
        record.states.push_back(features);
        record.players.push_back(nextPlayer);

        

        if (bestAIMove.segmentIndex >= 0 && players[currentPlayer].hasMeeple()) {
            const auto& segs = rotatedTile.getSegments();

            if (bestAIMove.segmentIndex < static_cast<int>(segs.size())) {

                TileType targetType = segs[bestAIMove.segmentIndex].type;
                const Tile& placedTile = state.getBoard().getTile(bestAIMove.move.pos);

                bool placed = false;
                for (const auto& seg : placedTile.getSegments()) {
                    if (seg.type == targetType && seg.id >= 0) {
                        state.placeMeeple(seg, bestAIMove.move.pos, currentPlayer);
                        players[currentPlayer].placeMeeple();
                        placed = true;
                        break;
                    }
                }
                
                if (!placed) {
                    std::cerr << "WARNING: could not place meeple, "
                        << "targetType=" << targetType << "\n";
                }
            }
        }

        auto closedRegions = state.checkAndCloseRegions(bestAIMove.move.pos);

        for (const auto& region : closedRegions) {
            if (region.meeples.empty()) {
                continue;
            }

            std::unordered_map<int, int> meepleCount; 
            for (const auto& meeple : region.meeples) {
                int p = meeple.getPlayer();
                if (p >= 0 && p < static_cast<int>(players.size())) {
                    meepleCount[p]++;
                }
            }

            if (meepleCount.empty()) {
                continue;
            }

            int maxCount = 0;
            for (const auto& pair : meepleCount) {
                maxCount = std::max(maxCount, pair.second);
            }
            for (const auto& pair : meepleCount) {
                if (pair.second == maxCount) {
                    players[pair.first].addScore(region.score);
                }
            }
            for (const auto& meeple : region.meeples) {
                if (meeple.getPlayer() >= 0 && meeple.getPlayer() < static_cast<int>(players.size())) {
                    players[meeple.getPlayer()].returnMeeple();
                }
            }
        }
        currentPlayer = (currentPlayer + 1) % numPlayers;
    }

    auto finalScores = state.getScoreCalc().calculateFinalScores(players.size());

    for (size_t i = 0; i < players.size(); ++i) {
        players[i].addScore(finalScores[i]);
        record.finalScores[i] = players[i].getScore();
    }

    record.winner = 0;
    int maxScore = players[0].getScore();
    for (int i = 1; i < numPlayers; ++i) {
        if (players[i].getScore() > maxScore) {
            maxScore = players[i].getScore();
            record.winner = i;
        }
    }

    return record;
}

void SelfPlayTrainer::markRewards(GameRecord& record, ExperienceBuffer& localBuffer) {
    int n = static_cast<int>(record.states.size());

    int totalScore = 0;
    for (int score : record.finalScores) {
        totalScore += score;
    }

    for (size_t i = 0; i < record.states.size(); ++i) {
        int playerIdx = record.players[i];
        int myScore = record.finalScores[playerIdx];
        int oppScore = record.finalScores[1 - playerIdx];
        int diff = myScore - oppScore;
        int total = myScore + oppScore;
        float winSignal = (total > 0) ? static_cast<float>(diff) / static_cast<float>(total) : 0.0f;

        float margin = static_cast<float>(diff) / 50.0f;
        margin = std::clamp(margin, -1.0f, 1.0f);
        float finalSignal = 0.7f * winSignal + 0.3f * margin;

        int stepFromEnd = n - 1 - static_cast<int>(i);
        float gamma = std::pow(0.95f, stepFromEnd);

        float immediate = record.immediateRewards[i] / 20.0f;
        immediate = std::clamp(immediate, -1.0f, 1.0f);
        immediate *= gamma;

        float reward = 0.6f * (finalSignal * gamma) + 0.4f * immediate;
        reward = std::clamp(reward, -1.0f, 1.0f);

        localBuffer.add(record.states[i], reward);
    }
}

void SelfPlayTrainer::train(int numGames, bool saveEvery, int numThreads) {
    if (numThreads <= 0) {
        numThreads = std::max(1u, std::thread::hardware_concurrency());
    }
    std::cout << "Running on " << numThreads << " threads\n";

    std::vector<std::thread> threads;
    std::vector<ExperienceBuffer> localBuffers(numThreads, ExperienceBuffer(4000000 / numThreads + 1));
    std::vector<std::mutex> localMutxes(numThreads);
    std::atomic<int> completedGames{ 0 };

    for (int i = 0; i < numThreads; ++i) {
        int start = i * (numGames / numThreads);
        int end = (i == numThreads - 1) ? numGames : start + (numGames / numThreads);

        threads.emplace_back([&, i, start, end]() {
            auto localEval = evaluator->clone();
            std::mt19937 localRng(std::random_device{}());

            for (int game = start; game < end; ++game) {
                auto record = playOneGame(localEval.get(), localRng);
                std::lock_guard<std::mutex> lock(localMutxes[i]);
                markRewards(record, localBuffers[i]);

                int done = ++completedGames;
                if (done % 100 == 0) {
                    std::cout << "Completed " << done << " / " << numGames << " games\n";
                }

                if (saveEvery && (done % 5000 == 0)) {
                    std::lock_guard<std::mutex> lock(bufferMutex);
                    ExperienceBuffer snapshotBuffer(4000000);
                    for (int j = 0; j < numThreads; ++j) {
                        std::lock_guard<std::mutex> localLock(localMutxes[j]);
                        for (const auto& exp : localBuffers[j].getAllSamples()) {
                            snapshotBuffer.add(exp);
                        }
                    }
                    std::string filename = "data/datasets/experience_game_" + std::to_string(done) + ".bin";
                    snapshotBuffer.saveToFile(filename);
                }
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    for (auto& local : localBuffers) {
        auto samples = local.getAllSamples();
        for (const auto& exp : samples) {
            buffer.add(exp);
        }
    }

    std::cout << "Training complete! Total experiences: " << buffer.size() << "\n";

    /*for (int game = 0; game < numGames; ++game) {
        auto record = playOneGame();

        markRewards(record);

        if (saveEvery && (game + 1) % 5000 == 0) {
            std::string filename = "data/datasets/experiences_game_" + std::to_string(game + 1) + ".bin";
            buffer.saveToFile(filename);
            std::cout << "Saved buffer after " << (game + 1) << " games. Buffer size: " << buffer.size() << "\n";
        }

        if ((game + 1) % 100 == 0) {
            std::cout << "Completed " << (game + 1) << " games. Buffer size: "
                << buffer.size() << "\n";
        }
    }

    std::cout << "Training complete! Total experiences: " << buffer.size() << "\n";*/
}

void SelfPlayTrainer::saveBuffer(const std::string& filename) const {
    buffer.saveToFile(filename);
}

void SelfPlayTrainer::loadBuffer(const std::string& filename) {
    buffer.loadFromFile(filename);
}

const ExperienceBuffer& SelfPlayTrainer::getBuffer() const {
    return buffer;
}

int SelfPlayTrainer::playOneGame(IEvaluator* player1, IEvaluator* player2) {
    GameState state;
    std::vector<Player> players;
    Deck deck;
    int currentPlayer = 0;
    const int numPlayers = 2;

    players.emplace_back("Player1");
    players.emplace_back("Player2");

    if (!deck.isRiverEmpty()) {
        Tile startTile = TileFactory::createRiver("StartRiver");
        state.placeTile(startTile, { 0, 0 });
    }

    while (!deck.isRiverEmpty()) {
        Tile tile = deck.drawRiver();
        GameStateSnapshot snapshot(state);
        const auto& moves = snapshot.getValidMoves(tile);

        if (moves.empty()) {
            currentPlayer = (currentPlayer + 1) % numPlayers;
            continue;
        }

        IEvaluator* currentEval = (currentPlayer == 0) ? player1 : player2;

        NeuralEvaluator* neural = dynamic_cast<NeuralEvaluator*>(currentEval);
        MCTSEvaluator* mctsEval = dynamic_cast<MCTSEvaluator*>(currentEval);

        AIMove bestAIMove(moves[0]);
        float bestScore = -99999.0f;

        if (mctsEval) {
            mctsEval->setContext(state.getBoard(), state.getRegionManager(), players, deck, currentPlayer);
            bestAIMove = mctsEval->search(state.getBoard(), state.getRegionManager(), tile, players, deck, currentPlayer);
            bestScore = bestAIMove.score;
        }
        else {
            if (neural) {
                neural->setContext(players, deck);
            }
            for (const auto& move : moves) {
                auto eval = currentEval->evalute(snapshot, tile, move, currentPlayer);
                if (eval.score > bestScore && eval.isLegal) {
                    bestScore = eval.score;
                    bestAIMove = eval.aiMove;
                }
            }
        }

        Tile rotatedTile = tile;
        for (int i = 0; i < bestAIMove.move.rotation; ++i) {
            rotatedTile.rotate();
        }
        state.placeTile(rotatedTile, bestAIMove.move.pos);

        if (bestAIMove.segmentIndex >= 0 && players[currentPlayer].hasMeeple()) {
            const auto& segs = rotatedTile.getSegments();
            if (bestAIMove.segmentIndex < static_cast<int>(segs.size())) {
                TileType targetType = segs[bestAIMove.segmentIndex].type;
                if (targetType != TileType::River) {
                    const Tile& placedTile = state.getBoard().getTile(bestAIMove.move.pos);
                    for (const auto& seg : placedTile.getSegments()) {
                        if (seg.type == targetType && seg.id >= 0) {
                            state.placeMeeple(seg, bestAIMove.move.pos, currentPlayer);
                            players[currentPlayer].placeMeeple();
                            break;
                        }
                    }
                }
            }
        }

        auto closedRegions = state.checkAndCloseRegions(bestAIMove.move.pos);
        for (const auto& region : closedRegions) {
            if (region.meeples.empty()) continue;

            std::unordered_map<int, int> meepleCount;
            for (const auto& meeple : region.meeples) {
                meepleCount[meeple.getPlayer()]++;
            }

            int maxCount = 0;
            for (const auto& pair : meepleCount) {
                maxCount = std::max(maxCount, pair.second);
            }
            for (const auto& pair : meepleCount) {
                if (pair.second == maxCount) {
                    players[pair.first].addScore(region.score);
                }
            }
            for (const auto& meeple : region.meeples) {
                players[meeple.getPlayer()].returnMeeple();
            }
        }

        currentPlayer = (currentPlayer + 1) % numPlayers;
    }

    while (!deck.isEmpty()) {
        Tile tile = deck.draw();
        GameStateSnapshot snapshot(state);
        const auto& moves = snapshot.getValidMoves(tile);

        if (moves.empty()) {
            currentPlayer = (currentPlayer + 1) % numPlayers;
            continue;
        }


        IEvaluator* currentEval = (currentPlayer == 0) ? player1 : player2;

        NeuralEvaluator* neural = dynamic_cast<NeuralEvaluator*>(currentEval);
        MCTSEvaluator* mctsEval = dynamic_cast<MCTSEvaluator*>(currentEval);

        AIMove bestAIMove(moves[0]);
        float bestScore = -99999.0f;

        if (mctsEval) {
            mctsEval->setContext(state.getBoard(), state.getRegionManager(), players, deck, currentPlayer);
            bestAIMove = mctsEval->search(state.getBoard(), state.getRegionManager(), tile, players, deck, currentPlayer);
            bestScore = bestAIMove.score;
        }
        else {
            if (neural) {
                neural->setContext(players, deck);
            }
            for (const auto& move : moves) {
                auto eval = currentEval->evalute(snapshot, tile, move, currentPlayer);
                if (eval.score > bestScore && eval.isLegal) {
                    bestScore = eval.score;
                    bestAIMove = eval.aiMove;
                }
            }
        }

        Tile rotatedTile = tile;
        for (int i = 0; i < bestAIMove.move.rotation; ++i) {
            rotatedTile.rotate();
        }
        state.placeTile(rotatedTile, bestAIMove.move.pos);


        if (bestAIMove.segmentIndex >= 0 && players[currentPlayer].hasMeeple()) {
            const auto& segs = rotatedTile.getSegments();
            if (bestAIMove.segmentIndex < static_cast<int>(segs.size())) {
                TileType targetType = segs[bestAIMove.segmentIndex].type;
                const Tile& placedTile = state.getBoard().getTile(bestAIMove.move.pos);
                for (const auto& seg : placedTile.getSegments()) {
                    if (seg.type == targetType && seg.id >= 0) {
                        state.placeMeeple(seg, bestAIMove.move.pos, currentPlayer);
                        players[currentPlayer].placeMeeple();
                        break;
                    }
                }
            }
        }

        auto closedRegions = state.checkAndCloseRegions(bestAIMove.move.pos);
        for (const auto& region : closedRegions) {
            if (region.meeples.empty()) continue;

            std::unordered_map<int, int> meepleCount;
            for (const auto& meeple : region.meeples) {
                meepleCount[meeple.getPlayer()]++;
            }

            int maxCount = 0;
            for (const auto& pair : meepleCount) {
                maxCount = std::max(maxCount, pair.second);
            }
            for (const auto& pair : meepleCount) {
                if (pair.second == maxCount) {
                    players[pair.first].addScore(region.score);
                }
            }
            for (const auto& meeple : region.meeples) {
                players[meeple.getPlayer()].returnMeeple();
            }
        }

        currentPlayer = (currentPlayer + 1) % numPlayers;
    }

    auto finalScores = state.getScoreCalc().calculateFinalScores(players.size());
    for (size_t i = 0; i < players.size(); ++i) {
        players[i].addScore(finalScores[i]);
    }

    if (players[0].getScore() > players[1].getScore()) return 0;
    if (players[1].getScore() > players[0].getScore()) return 1;
    return -1; 
}