#include "ai/MCTSWithNN.h"

MCTSWithNN::MCTSWithNN(NeuralTrainer* trainer, FeatureExtractor* extractor, const PlacementValidator& validator, int simulations, int tileSamples)
	: trainer(trainer),
	extractor(extractor),
	validator(validator),
	simulations(simulations),
	rng(std::random_device{}())
{}

Move MCTSWithNN::search(const Board& board, const RegionManager& rm, const Tile& currentTile, const std::vector<Player>& players, const Deck& deck, int playerIndex) {
	simDeck = &deck;

	auto root = std::make_unique<MCTSNode>();
	root->board = board;
	root->rm = rm;
	root->players = players;
	root->tile = currentTile;
	root->hasTile = true;
	root->currentPlayer = playerIndex;
	root->tilesleftRiver = deck.remainingRivers();
	root->tilesLeftNormal = deck.remaining();

	expand(root.get());

	if (root->children.empty()) {
		/*std::cerr << "MCTS: no moves available\n";*/
		return Move{};
	}

	for (int simulation = 0; simulation < simulations; ++simulation) {
		MCTSNode* leaf = select(root.get());
		float value;

		if (isTerminal(leaf)) {
			value = finalScoreEvaluate(leaf);
		}
		else {
			expand(leaf);
			if (leaf->children.empty()) {
				value = finalScoreEvaluate(leaf);
			}
			else {
				value = neuralEvaluate(leaf->board, leaf->rm, leaf->players, leaf->currentPlayer, *simDeck);
			}
		}
		backpropagate(leaf, value);
	}

	MCTSNode* bestChild = nullptr;
	int bestVisits = -1;
	for (auto& child : root->children) {
		if (child->visits > bestVisits) {
			bestVisits = child->visits;
			bestChild = child.get();
		}
	}

	if (!bestChild) {
		return Move{};
	}

	//std::cout << "MCTS best move visits=" << bestVisits << " value=" << bestChild->getValue() << "\n";
	return bestChild->move;
}

MCTSNode* MCTSWithNN::select(MCTSNode* root) {
	MCTSNode* node = root;

	while (node->expanded && !node->children.empty()) {
		MCTSNode* best = nullptr;
		float bestScore = -std::numeric_limits<float>::infinity();

		for (auto& child : node->children) {
			float score = ucb(child.get());
			if (score > bestScore) {
				bestScore = score;
				best = child.get();
			}
		}
		node = best;
	}
	return node;
}

void MCTSWithNN::expand(MCTSNode* node) {
	if (node->expanded) {
		return;
	}
	node->expanded = true;

	if (!node->hasTile) {
		bool riverPhase = node->tilesleftRiver > 0;
		if (!riverPhase && node->tilesLeftNormal == 0) {
			return;
		}

		node->tile = sampleTile(riverPhase);
		node->hasTile = true;
		if (riverPhase) {
			node->tilesleftRiver--;
		}
		else {
			node->tilesLeftNormal--;
		}
	}

	MoveGenerator moveGen(validator);
	auto moves = moveGen.generateMoves(node->tile, node->board);

	if (moves.empty()) {
		auto passChild = std::make_unique<MCTSNode>();
		passChild->parent = node;
		passChild->players = node->players;
		passChild->board = node->board;
		passChild->rm = node->rm;
		passChild->currentPlayer = (node->currentPlayer + 1) % static_cast<int>(node->players.size());
		passChild->tilesleftRiver = node->tilesleftRiver;
		passChild->tilesLeftNormal = node->tilesLeftNormal;
		node->children.push_back(std::move(passChild));
		return;
	}

	for (const auto& move : moves) {
		auto child = std::make_unique<MCTSNode>();
		child->parent = node;
		child->move = move;
		child->players = node->players;
		child->board = node->board;
		child->rm = node->rm;
		
		Tile rotated = node->tile;
		for (int i = 0; i < move.rotation; ++i) {
			rotated.rotate();
		}

		child->rm.onTilePlaced(rotated, move.pos, child->board);
		child->board.setTile(move.pos, rotated);

		creditClosedRegions(child.get(), move.pos);

		child->currentPlayer = (node->currentPlayer + 1) % static_cast<int>(node->players.size());
		child->tilesleftRiver = node->tilesleftRiver;
		child->tilesLeftNormal = node->tilesLeftNormal;

		node->children.push_back(std::move(child));
	}
}

void MCTSWithNN::backpropagate(MCTSNode* node, float value) {
	while (node != nullptr) {
		node->visits++;
		node->totalValue += value;
		value = -value;
		node = node->parent;
	}
}

bool MCTSWithNN::isTerminal(const MCTSNode* node) const {
	return !node->hasTile && node->tilesleftRiver == 0 && node->tilesLeftNormal == 0;
}

float MCTSWithNN::ucb(MCTSNode* node, float c) const {
	if (node->visits == 0) {
		return std::numeric_limits<float>::infinity();
	}

	float exploitation = node->totalValue / node->visits;
	float exploration = c * std::sqrt(std::log(static_cast<float>(node->parent->visits)) / node->visits);

	return exploration + exploitation;
}

Tile MCTSWithNN::sampleTile(bool riverPhase) {
	return simDeck->peekRandom(rng, riverPhase);
}

float MCTSWithNN::neuralEvaluate(const Board& board, const RegionManager& rm, const std::vector<Player>& players, int playerIndex, const Deck& deck) {
	if (!trainer || !trainer->isReady()) {
		return 0.0f;
	}

	auto features = extractor->extractFromBoardAndRM(board, rm, players, playerIndex, deck);
	return trainer->predict(features);
}

float MCTSWithNN::finalScoreEvaluate(MCTSNode* node) {
	ScoreCalculator calc(node->rm, node->board);
	auto finalScores = calc.calculateFinalScores(node->players.size());
	int myIdx = node->currentPlayer;
	int oppIdx = 1 - myIdx;
	int myScore = node->players[myIdx].getScore() + finalScores[myIdx];
	int oppScore = node->players[oppIdx].getScore() + finalScores[oppIdx];
	int total = myScore + oppScore;

	return total > 0 ? static_cast<float>(myScore - oppScore) / total : 0.0f;
}

void MCTSWithNN::creditClosedRegions(MCTSNode* node, Position pos) {
	const Tile& placedTile = node->board.getTile(pos);
	std::set<std::pair<TileType, int>> processed;
	ScoreCalculator calc(node->rm, node->board);

	auto creditMeeples = [&](const std::vector<Meeple>& meeples, int score) {
		if (meeples.empty() || score == 0) {
			return;
		}
		std::unordered_map<int, int> count;
		for (const auto& meeple : meeples) {
			count[meeple.getPlayer()]++;
		}
		int maxCount = 0;
		for (const auto& pair : count) {
			maxCount = std::max(maxCount, pair.second);
		}
		for (const auto& pair : count) {
			if (pair.second == maxCount && pair.first >= 0 && pair.first < static_cast<int>(node->players.size())) {
				node->players[pair.first].addScore(score);
			}
		}
		};

	for (const Segment& seg : placedTile.getSegments()) {
		if (seg.type == TileType::River || seg.type == TileType::Field || seg.type == TileType::Crossroad) {
			continue;
		}

		if (seg.type == TileType::Monastery) {
			auto result = calc.calcMonasteryScore(pos);
			if (result.isClosed) {
				creditMeeples(node->rm.getMonasteryMeeples(pos), result.score);
				node->rm.clearMonasteryMeeples(pos);
			}
			continue;
		}

		if (seg.id < 0) {
			continue;
		}

		int root = node->rm.getRegion(seg.type).getRoot(seg.id);
		auto key = std::make_pair(seg.type, root);
		if (processed.count(key)) {
			continue;
		}
		processed.insert(key);

		ScoreResult result;
		if (seg.type == TileType::City) {
			result = calc.calcCityScore(seg.id);
		}
		else if (seg.type == TileType::Road) {
			result = calc.calcRoadScore(seg.id);
		}
		else {
			continue;
		}

		if (result.isClosed) {
			creditMeeples(node->rm.getMeeples(seg.id, seg.type), result.score);
			node->rm.clearMeeples(seg.id, seg.type);
		}
	}

	const std::array<Position, 8> neighbors = { {
		{pos.x - 1, pos.y - 1}, {pos.x, pos.y - 1}, {pos.x + 1, pos.y - 1},
		{pos.x - 1, pos.y},                          {pos.x + 1, pos.y},
		{pos.x - 1, pos.y + 1}, {pos.x, pos.y + 1}, {pos.x + 1, pos.y + 1}
	} };

	for (const Position& neighborPos : neighbors) {
		if (!node->board.hasTile(neighborPos)) {
			continue;
		}
		const Tile& neighborTile = node->board.getTile(neighborPos);
		for (const Segment& seg : neighborTile.getSegments()) {
			if (seg.type != TileType::Monastery) {
				continue;
			}
			auto result = calc.calcMonasteryScore(neighborPos);
			if (result.isClosed) {
				creditMeeples(node->rm.getMonasteryMeeples(neighborPos), result.score);
				node->rm.clearMonasteryMeeples(neighborPos);
			}
		}
	}
}