#include "ai/FeatureExtractor.h"
#include <algorithm>

std::vector<float> FeatureExtractor::extract(const GameState& state, const std::vector<Player>& players, int playerIndex, const Deck& deck) const {
	std::vector<float> features;
	features.reserve(FEATURE_COUNT);

	addGlobalFeature(state.getBoard(), deck, features);
	addPlayerFeature(players, playerIndex, features);
	addBoardFeature(state.getBoard(), features);
	addRegionFeature(state.getBoard(), state.getRegionManager(), playerIndex, features);

	if (features.size() != FEATURE_COUNT) {
		std::cerr << "WARMIMG: Features count mismatch! " << "Expected: " << FEATURE_COUNT << " got " << features.size() << "\n";
	}

	while (features.size() < FEATURE_COUNT) {
		features.push_back(0.0f);
	}

	if (features.size() > FEATURE_COUNT) {
		features.resize(FEATURE_COUNT);
	}

	if (features.empty()) {
		std::cerr << "ERROR: extract() returned empty vector!\n";
	}

	return features;
}

std::vector<float> FeatureExtractor::extractFromSnapshot(const GameStateSnapshot& snapshot, const std::vector<Player>& players, int playerIndex, const Deck& deck) const {
	std::vector<float> features;
	features.reserve(FEATURE_COUNT);

	addGlobalFeature(snapshot.getBoard(), deck, features);
	addPlayerFeature(players, playerIndex, features);
	addBoardFeature(snapshot.getBoard(), features);
	addRegionFeature(snapshot.getBoard(), snapshot.getRegion(), playerIndex, features);

	if (features.size() != FEATURE_COUNT) {
		std::cerr << "WARMIMG: Features count mismatch! " << "Expected: " << FEATURE_COUNT << " got " << features.size() << "\n";
	}

	while (features.size() < FEATURE_COUNT) {
		features.push_back(0.0f);
	}

	if (features.size() > FEATURE_COUNT) {
		features.resize(FEATURE_COUNT);
	}

	if (features.empty()) {
		std::cerr << "ERROR: extract() returned empty vector!\n";
	}

	return features;
}

std::vector<float> FeatureExtractor::extractAfterMove(const GameStateSnapshot& snapshot, const std::vector<Player>& players, int playerIndex, const Deck& deck, const Tile& tile, const Move& move, Board* outBoard, RegionManager* outRM) const {
	Board boardCopy = snapshot.getBoard();
	RegionManager rmCopy = snapshot.getRegion();

	Tile rotatedTile = tile;
	for (int i = 0; i < move.rotation; ++i) {
		rotatedTile.rotate();
	}

	rmCopy.onTilePlaced(rotatedTile, move.pos, boardCopy);
	boardCopy.setTile(move.pos, rotatedTile);

	std::vector<float> features;
	features.reserve(FEATURE_COUNT);

	addGlobalFeature(boardCopy, deck, features);
	addPlayerFeature(players, playerIndex, features);
	addBoardFeature(boardCopy, features);
	addRegionFeature(boardCopy, rmCopy, playerIndex, features);

	while (features.size() < FEATURE_COUNT) {
		features.push_back(0.0f);
	}

	if (features.size() > FEATURE_COUNT) {
		features.resize(FEATURE_COUNT);
	}

	if (outBoard) {
		*outBoard = std::move(boardCopy);
	}
	if (outRM) {
		*outRM = std::move(rmCopy);
	}

	return features;
}

std::vector<float> FeatureExtractor::extractFromBoardAndRM(const Board& board, const RegionManager& rm, const std::vector<Player>& players, int playerIndex, const Deck& deck) const {
	std::vector<float> features;
	features.reserve(FEATURE_COUNT);
	addGlobalFeature(board, deck, features);
	addPlayerFeature(players, playerIndex, features);
	addBoardFeature(board, features);
	addRegionFeature(board, rm, playerIndex, features);

	while (features.size() < FEATURE_COUNT) {
		features.push_back(0.0f);
	}

	if (features.size() > FEATURE_COUNT) {
		features.resize(FEATURE_COUNT);
	}

	return features;
}

void FeatureExtractor::addGlobalFeature(const Board& board, const Deck& deck, std::vector<float>& out) const {
	int tileCount = board.getAllTiles().size();
	int totalTiles = tileCount + deck.remaining();


	out.push_back(normalize(tileCount, 72));
	out.push_back(normalize(deck.remaining(), 72));
	float gameProgress = normalize(tileCount, 72);
	out.push_back(gameProgress);

	if (board.isEmpty()) {
		out.push_back(0.0f);
		out.push_back(0.0f);
		out.push_back(1.0f);
		out.push_back(0.0f);
		out.push_back(0.0f);
		return;
	}

	int minX = 999, maxX = -999, minY = 999, maxY = -999;
	for (const auto& pos : board.getAllTiles()) {
		minX = std::min(minX, pos.first.x);
		minY = std::min(minY, pos.first.y);
		maxX = std::max(maxX, pos.first.x);
		maxY = std::max(maxY, pos.first.y);
	}

	int width = maxX - minX + 1;
	int height = maxY - minY + 1;
	out.push_back(normalize(width, 30));
	out.push_back(normalize(height, 30));
	out.push_back(gameProgress < 0.33f ? 1.0f : 0.0f);
	out.push_back(gameProgress >= 0.33f && gameProgress < 0.66f ? 1.0f : 0.0f);
	out.push_back(gameProgress >= 0.66f ? 1.0f : 0.0f);
}

void FeatureExtractor::addPlayerFeature(const std::vector<Player>& players, int playerIndex, std::vector<float>& out) const {
	for (size_t i = 0; i < 5; ++i) {
		if (i < players.size()) {
			out.push_back(normalizeScore(players[i].getScore()));
		}
		else {
			out.push_back(0.0f);
		}
	}

	int myScore = players[playerIndex].getScore();
	int maxScore = 0;
	for (const auto& player : players) {
		maxScore = std::max(maxScore, player.getScore());
	}
	out.push_back(normalize(maxScore - myScore, 100));

	for (size_t i = 0; i < 5; ++i) {
		if (i < players.size()) {
			out.push_back(normalize(players[i].getMeepleCount(), 7));
		}
		else {
			out.push_back(0.0f);
		}
	}

	int myMeeples = players[playerIndex].getMeepleCount();
	for (size_t i = 0; i < 5; ++i) {
		if (i < players.size() && static_cast<int>(i) != playerIndex) {
			out.push_back(normalize(myMeeples - players[i].getMeepleCount(), 7));
		}
		else {
			out.push_back(0.0f);
		}
	}

	bool isLeading = true;
	for (const auto& player : players) {
		if (player.getScore() > players[playerIndex].getScore()) {
			isLeading = false;
			break;
		}
	}
	out.push_back(isLeading ? 1.0f : 0.0f);

	out.push_back(normalize(myMeeples, 7));
}

void FeatureExtractor::addBoardFeature(const Board& board, std::vector<float>& out) const {
	const int GRID_SIZE = 8;
	std::vector<int> density(GRID_SIZE * GRID_SIZE, 0);

	if (board.isEmpty()) {
		for (int i = 0; i < 64; ++i) {
			out.push_back(0.0f);
		}
		for (int i = 0; i < 10; ++i) {
			out.push_back(0.0f);
		}
		return;
	}

	int minX = 999, maxX = -999, minY = 999, maxY = -999;
	for (const auto& pos : board.getAllTiles()) {
		minX = std::min(minX, pos.first.x);
		minY = std::min(minY, pos.first.y);
		maxX = std::max(maxX, pos.first.x);
		maxY = std::max(maxY, pos.first.y);
	}

	int rangeX = maxX - minX + 1;
	int rangeY = maxY - minY + 1;

	for (const auto& pos : board.getAllTiles()) {
		int gx = (pos.first.x - minX) * GRID_SIZE / rangeX;
		int gy = (pos.first.y - minY) * GRID_SIZE / rangeY;

		gx = std::clamp(gx, 0, GRID_SIZE - 1);
		gy = std::clamp(gy, 0, GRID_SIZE - 1);

		density[gy * GRID_SIZE + gx]++;
	}

	for (int count : density) {
		out.push_back(normalize(count, 10));
	}

	std::set<Position> occupied;
	for (const auto& pair : board.getAllTiles()) {
		occupied.insert(pair.first);
	}
	int frontierCount = 0;
	for (const auto& pair : board.getAllTiles()) {
		const std::array<Position, 4> neighbors = { {
			{pair.first.x, pair.first.y + 1}, {pair.first.x + 1, pair.first.y},
			{pair.first.x, pair.first.y - 1}, {pair.first.x - 1, pair.first.y}
		} };
		for (const auto& neighbor : neighbors) {
			if (!occupied.count(neighbor)) {
				frontierCount++;
			}
		}
	}
	out.push_back(normalize(frontierCount, 100));

	const int ZONES = 3;
	std::vector<int> zones(ZONES * ZONES, 0);
	for (const auto& pair : board.getAllTiles()) {
		int zx = (pair.first.x - minX) * ZONES / rangeX;
		int zy = (pair.first.y - minY) * ZONES / rangeY;
		zx = std::clamp(zx, 0, ZONES - 1);
		zy = std::clamp(zy, 0, ZONES - 1);
		zones[zy * ZONES + zx]++;
	}
	for (int z : zones) {
		out.push_back(normalize(z, 20));
	}
}

void FeatureExtractor::addRegionFeature(const Board& board, const RegionManager& rm, int playerIndex, std::vector<float>& out) const {
	const auto& cityRegion = rm.getRegion(TileType::City);
	const auto& roadRegion = rm.getRegion(TileType::Road);
	const auto& fieldRegion = rm.getRegion(TileType::Field);

	int totalCities = 0;
	int myCities = 0;
	int closedCities = 0;
	int myCityScore = 0;
	int oppCityScore = 0;
	int myMeeplesInCities = 0;
	int oppMeeplesInCities = 0;
	int myClosedCities = 0;
	
	for (int root : cityRegion.getAllRoots()) {
		totalCities++;
		bool closed = cityRegion.isClosed(root);
		if (closed) {
			closedCities++;
		}

		int tileCount = cityRegion.getTileCount(root);
		auto meeples = cityRegion.getMeeplesByRoot(root);
		for (const auto& meeple : meeples) {
			if (meeple.getPlayer() == playerIndex) {
				myMeeplesInCities++;
				if (!closed) {
					myCityScore += tileCount * 2;
				}
				if (closed) {
					myClosedCities++;
				}
				myCities++;
				break;
			}
			else {
				oppMeeplesInCities++;
				if (!closed) {
					oppCityScore += tileCount * 2;
				}
			}
		}
	}
	out.push_back(normalize(totalCities, 30));
	out.push_back(normalize(myCities, 20));
	out.push_back(normalize(closedCities, 20));
	out.push_back(normalize(totalCities - closedCities, 20));
	out.push_back(normalizeScore(myCityScore));
	out.push_back(normalizeScore(oppCityScore));
	out.push_back(normalize(myMeeplesInCities, 7));
	out.push_back(normalize(oppMeeplesInCities, 7));
	out.push_back(normalize(myClosedCities, 20));

	int totalRoads = 0;
	int myRoads = 0;
	int closedRoads = 0;
	int myRoadScore = 0;
	int oppRoadScore = 0;
	int myMeeplesInRoads = 0;
	int oppMeeplesInRoads = 0;
	int myClosedRoads = 0;

	for (int root : roadRegion.getAllRoots()) {
		totalRoads++;
		bool closed = roadRegion.isClosed(root);
		if (closed) {
			closedRoads++;
		}

		int tileCount = roadRegion.getTileCount(root);
		auto meeples = roadRegion.getMeeplesByRoot(root);
		for (const auto& meeple : meeples) {
			if (meeple.getPlayer() == playerIndex) {
				myMeeplesInRoads++;
				if (!closed) {
					myRoadScore += tileCount;
				}
				if (closed) {
					myClosedRoads++;
				}
				myRoads++;
				break;
			}
			else {
				oppMeeplesInRoads++;
				if (!closed) {
					oppRoadScore += tileCount;
				}
			}
		}
	}
	out.push_back(normalize(totalRoads, 40));
	out.push_back(normalize(myRoads, 20));
	out.push_back(normalize(closedRoads, 30));
	out.push_back(normalize(totalRoads - closedRoads, 30));
	out.push_back(normalizeScore(myRoadScore));
	out.push_back(normalizeScore(oppRoadScore));
	out.push_back(normalize(myMeeplesInRoads, 7));
	out.push_back(normalize(oppMeeplesInRoads, 7));
	out.push_back(normalize(myClosedRoads, 30));

	int totalFields = 0;
	int myFields = 0;
	int myMeeplesInFields = 0;
	int oppMeeplesInFields = 0;

	for (int root : fieldRegion.getAllRoots()) {
		totalFields++;

		auto meeples = fieldRegion.getMeeplesByRoot(root);
		for (const auto& meeple : meeples) {
			if (meeple.getPlayer() == playerIndex) {
				myMeeplesInFields++;
				myFields++;
				break;
			}
			else {
				oppMeeplesInFields++;
			}
		}
	}
	out.push_back(normalize(totalFields, 20));
	out.push_back(normalize(myFields, 10));
	out.push_back(normalize(myMeeplesInFields, 7));
	out.push_back(normalize(oppMeeplesInFields, 7));

	int totalMonasteries = 0;
	int myMonasteries = 0;
	int oppMonasteries = 0;

	for (const auto& pair : board.getAllTiles()) {
		for (const auto& seg : pair.second.getSegments()) {
			if (seg.type != TileType::Monastery) {
				continue;
			}
			totalMonasteries++;
			auto meeples = rm.getMonasteryMeeples(pair.first);
			for (const auto& meeple : meeples) {
				if (meeple.getPlayer() == playerIndex) {
					myMonasteries++;
				}
				else {
					oppMonasteries++;
				}
			}
		}
	}
	out.push_back(normalize(totalMonasteries, 10));
	out.push_back(normalize(myMonasteries, 5));
	out.push_back(normalize(oppMonasteries, 5));
	out.push_back(normalize(myMonasteries + oppMonasteries, 7));

	int totalMyMeeples = myMeeplesInCities + myMeeplesInRoads + myMeeplesInFields + myMonasteries;
	int totalOppMeeples = oppMeeplesInCities + oppMeeplesInRoads + oppMeeplesInFields + oppMonasteries;
	out.push_back(normalize(totalMyMeeples, 7));
	out.push_back(normalize(totalOppMeeples, 7));
}

float FeatureExtractor::normalize(int value, int max) const {
	return max > 0 ? value / static_cast<float>(max) : 0.0f;
}

float FeatureExtractor::normalize(float value, float max) const {
	return max > 0 ? value / max : 0.0f;
}

float FeatureExtractor::normalizeScore(int score, int maxScore) const {
	return maxScore > 0 ? score / static_cast<float>(maxScore) : 0.0f;
}