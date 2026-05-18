#pragma once
#include "RegionManager.h"
#include "tiles/TileType.h"
#include "common/Position.h"

struct ScoreResult {
    int score = 0;
    bool isClosed = false;
};

class ScoreCalculator {
public:
    ScoreCalculator(const RegionManager& regionManager, const Board& board);

    ScoreResult calcMonasteryScore(Position pos) const;
    ScoreResult calcCityScore(int segmentID) const;
    ScoreResult calcRoadScore(int segmentID) const;
    int calcFieldScore(int segmentID) const;

    std::vector<int> calculateAllFields() const;
    std::vector<int> calculateAllCities() const;
    std::vector<int> calculateAllRoads() const;
    std::vector<int> calculateAllMonasteries() const;

    std::vector<int> calculateFinalScores(int playerCount) const;

private:
    const RegionManager& regionManager;
    const Board& board;

    void distributeScore(const std::vector<Meeple>& meeples, int score, int playerCount, std::vector<int>& scores) const;

};