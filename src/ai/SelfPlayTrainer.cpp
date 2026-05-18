#include "ai/SelfPlayTrainer.h"
#include "ai/HeuristicEvaulator.h"
#include <iostream>
#include <fstream>

SelfPlayTrainer::SelfPlayTrainer() : buffer(200000), rng(std::random_device{}()) {}

SelfPlayTrainer::GameRecord SelfPlayTrainer::playOneGame() {
    GameRecord record;
    GameState state;
    std::vector<Player> players;
    Deck deck;
    int currentPlayer = 0;
    const int numPlayers = 2;


    players.emplace_back("AI_Red");
    players.emplace_back("AI_Blue");

    if (!deck.isEmpty()) {
        Tile startTile = TileFactory::create("StartTile");
        state.placeTile(startTile, { 0, 0 });
    }


    while (!deck.isEmpty()) {
        Tile tile = deck.draw();

        GameStateSnapshot snapshot(state);
        const auto& moves = snapshot.getValidMoves(tile);

        if (moves.empty()) {
            currentPlayer = (currentPlayer + 1) % numPlayers;
            continue;
        }

        HeuristicEvaulator evaluator;
        AIMove bestAIMove(moves[0]);
        float bestScore = -99999.0f;

        for (const auto& move : moves) {
            auto eval = evaluator.evalute(snapshot, tile, move, currentPlayer);

            if (eval.score > bestScore && eval.isLegal) {
                bestScore = eval.score;
                bestAIMove = eval.aiMove;
            }
        }

        auto features = extractor.extract(state, players, currentPlayer, deck);
        record.states.push_back(features);
        record.players.push_back(currentPlayer);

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

void SelfPlayTrainer::markRewards(GameRecord& record) {
    for (size_t i = 0; i < record.states.size(); ++i) {
        float reward = (record.players[i] == record.winner) ? 1.0f : -1.0f;
        buffer.add(record.states[i], reward);
    }
}

void SelfPlayTrainer::train(int numGames, bool saveEvery) {
    for (int game = 0; game < numGames; ++game) {
        auto record = playOneGame();

        markRewards(record);

        if (saveEvery && (game + 1) % 500 == 0) {
            std::string filename = "data/datasets/experiences_game_" + std::to_string(game + 1) + ".bin";
            buffer.saveToFile(filename);
            std::cout << "Saved buffer after " << (game + 1) << " games. Buffer size: " << buffer.size() << "\n";
        }

        if ((game + 1) % 100 == 0) {
            std::cout << "Completed " << (game + 1) << " games. Buffer size: "
                << buffer.size() << "\n";
        }
    }

    std::cout << "Training complete! Total experiences: " << buffer.size() << "\n";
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