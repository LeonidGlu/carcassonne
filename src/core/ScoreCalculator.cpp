#include "core/ScoreCalculator.h"

ScoreCalculator::ScoreCalculator(const RegionManager& regionManager, const Board& board) 
	: regionManager(regionManager), board(board) {}

ScoreResult ScoreCalculator::calcCityScore(int segmentID) const {
	const TypedRegion& region = regionManager.getRegion(TileType::City);

	bool closed = region.isClosed(segmentID);
	int tileCount = region.getTileCount(segmentID);

	int score = closed ? tileCount * 2 : tileCount;
	return ScoreResult{ score, closed };
}

ScoreResult ScoreCalculator::calcRoadScore(int segmentID) const {
	const TypedRegion& region = regionManager.getRegion(TileType::Road);

	bool closed = region.isClosed(segmentID);
	int tileCount = region.getTileCount(segmentID);

	int score = tileCount;
	return ScoreResult{ score, closed };
}

ScoreResult ScoreCalculator::calcMonasteryScore(Position pos) const {
	bool closed = regionManager.isMonasteryClosed(pos, board);
	int score = 1;

	for (int x = -1; x <= 1; x++) {
		for (int y = -1; y <= 1; y++) {
			if (x == 0 && y == 0) {
				continue;
			}
			if (board.hasTile({ pos.x + x, pos.y + y })) {
				score++;
			}
		}
	}
	return ScoreResult{ score, closed };
}

int ScoreCalculator::calcFieldScore(int segmentID) const {
	const TypedRegion& fieldRegion = regionManager.getRegion(TileType::Field);
	const TypedRegion& cityRegion = regionManager.getRegion(TileType::City);
	const Graph& regionGraph = regionManager.getRegionGraph();
	int fieldRoot = fieldRegion.getRoot(segmentID);
	int encodedField = regionManager.encodedRegion(TileType::Field, fieldRoot);

	std::set<int> scoredCityRoots;

	for (int neighbor : regionGraph.getNeighbors(encodedField)) {
		auto a = regionManager.decodedRegion(neighbor);

		if (a.first != TileType::City) {
			continue;
		}
		if (!cityRegion.isClosed(a.second)) {
			continue;
		}
		scoredCityRoots.insert(a.second);
	}

	return static_cast<int>(scoredCityRoots.size()) * 3;
}

void ScoreCalculator::distributeScore(const std::vector<Meeple>& meeples, int score, int playerCount, std::vector<int>& scores) const {
	if (meeples.empty() || score == 0) {
		return;
	}

	std::unordered_map<int, int> counts;
	for (const auto& meeple : meeples) {
		counts[meeple.getPlayer()]++;
	}
	int maxCount = 0;
	for (const auto& pair : counts) {
		maxCount = std::max(maxCount, pair.second);
	}

	for (const auto& pair : counts) {
		if (pair.second == maxCount && pair.first < playerCount) {
			scores[pair.first] += score;
		}
	}
}

std::vector<int> ScoreCalculator::calculateAllCities() const {
	const auto& cityRegion = regionManager.getRegion(TileType::City);
	std::vector<int> scores(5, 0);

	for (int root : cityRegion.getAllRoots()) {
		if (cityRegion.isClosed(root)) {
			continue;
		}

		auto meeples = cityRegion.getMeeplesByRoot(root);
		if (meeples.empty()) {
			continue;
		}

		auto result = calcCityScore(root);
		distributeScore(meeples, result.score, 5, scores);
	}

	return scores;
}

std::vector<int> ScoreCalculator::calculateAllRoads() const {
	const auto& roadRegion = regionManager.getRegion(TileType::Road);
	std::vector<int> scores(5, 0);

	for (int root : roadRegion.getAllRoots()) {
		if (roadRegion.isClosed(root)) {
			continue;
		}

		auto meeples = roadRegion.getMeeplesByRoot(root);
		if (meeples.empty()) {
			continue;
		}

		auto result = calcRoadScore(root);
		distributeScore(meeples, result.score, 5, scores);
	}

	return scores;
}

std::vector<int> ScoreCalculator::calculateAllMonasteries() const {
	std::vector<int> scores(5, 0);
	for (const auto& pair : board.getAllTiles()) {
		for (const auto& seg : pair.second.getSegments()) {
			if (seg.type != TileType::Monastery) {
				continue;
			}

			auto result = calcMonasteryScore(pair.first);
			if (result.isClosed) {
				break;
			}

			auto meeples = regionManager.getMonasteryMeeples(pair.first);
			if (meeples.empty()) {
				break;
			}

			for (const auto& meeple : meeples) {
				if (meeple.getPlayer() < 5) {
					scores[meeple.getPlayer()] += result.score;
				}
			}
			break;
		}
	}

	return scores;
}

std::vector<int> ScoreCalculator::calculateAllFields() const {
	const auto& fieldRegion = regionManager.getRegion(TileType::Field);
	std::vector<int> scores(5, 0);

	for (int root : fieldRegion.getAllRoots()) {
		auto meeples = fieldRegion.getMeeplesByRoot(root);
		if (meeples.empty()) {
			continue;
		}
		std::unordered_map<int, int> farmerCount;
		for (const auto& meeple : meeples) {
			if (meeple.getMeepleType() == MeepleType::Farmer) {
				farmerCount[meeple.getPlayer()]++;
			}
		}
		if (farmerCount.empty()) {
			continue;
		}

		int fieldScore = calcFieldScore(root);
		if (fieldScore == 0) {
			continue;
		}

		int maxFarmers = 0;
		for (const auto& pair : farmerCount) {
			maxFarmers = std::max(maxFarmers, pair.second);
		}

		for (const auto& pair : farmerCount) {
			if (pair.second == maxFarmers) {
				scores[pair.first] += fieldScore;
			}
		}
	}

	return scores;
}

std::vector<int> ScoreCalculator::calculateFinalScores(int playerCount) const {
	std::vector<int> total(playerCount, 0);

	auto cities = calculateAllCities();
	auto roads = calculateAllRoads();
	auto monasteries = calculateAllMonasteries();
	auto fields = calculateAllFields();

	for (int i = 0; i < playerCount; ++i) {
		total[i] += cities[i];
		total[i] += roads[i];
		total[i] += monasteries[i];
		total[i] += fields[i];
	}

	return total;
}