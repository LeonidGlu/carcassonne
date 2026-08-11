#include "ai/MCTSWithNN.h"

MCTSWithNN::MCTSWithNN(NeuralTrainer* trainer, FeatureExtractor* extractor, const PlacementValidator& validator, int simulations)
	: trainer(trainer),
	extractor(extractor),
	validator(validator),
	simulations(simulations),
	rng(std::random_device{}())
{}

AIMove MCTSWithNN::search(const Board& board, const RegionManager& rm, const Tile& currentTile, const std::vector<Player>& players, const Deck& deck, int playerIndex) {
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
		return AIMove{};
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
		if (!validator.canPlace([&] {
			Tile t = currentTile;
			for (int i = 0; i < child->move.rotation; ++i) t.rotate();
			return t;
			}(), child->move.pos, board)) {
			continue;
		}
		if (child->visits > bestVisits) {
			bestVisits = child->visits;
			bestChild = child.get();
		}
	}

	if (!bestChild) {
		MoveGenerator moveGen(validator);
		auto fallbackMoves = moveGen.generateMoves(currentTile, board);
		if (!fallbackMoves.empty()) {
			return AIMove(fallbackMoves[0]);
		}
		return AIMove{};
	}

	//std::cout << "MCTS best move visits=" << bestVisits << " value=" << bestChild->getValue() << "\n";
	AIMove result(bestChild->move, bestChild->meepleSegmentIndex);
	result.score = bestChild->getValue();


	std::cout << "MCTS: sim=" << simulations
		<< ", best visits=" << bestVisits
		<< ", score=" << bestChild->getValue()
		<< ", meepleSeg=" << bestChild->meepleSegmentIndex << "\n";
	return result;
}

MCTSNode* MCTSWithNN::select(MCTSNode* root) {
	MCTSNode* node = root;

	if (node->isChanceNode) {
		return node;
	}

	while (node->expanded && !node->children.empty()) {
		if (node->children.size() == 1 && node->children[0]->isChanceNode) {
			node = node->children[0].get();
			continue;
		}

		MCTSNode* best = nullptr;
		float bestScore = -std::numeric_limits<float>::infinity();

		for (auto& child : node->children) {
			if (child->isChanceNode) continue;

			float score = ucb(child.get());
			if (score > bestScore) {
				bestScore = score;
				best = child.get();
			}
		}

		if (!best) {
			for (auto& child : node->children) {
				if (child->isChanceNode) {
					return child.get();
				}
			}
			break;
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

	if (node->isChanceNode) {
		evaluateChanceNode(node);
		return;
	}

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
		placeMeepleGreedy(child.get(), move.pos, node->currentPlayer);

		child->currentPlayer = (node->currentPlayer + 1) % static_cast<int>(node->players.size());
		child->tilesleftRiver = node->tilesleftRiver;
		child->tilesLeftNormal = node->tilesLeftNormal;

		auto chanceChild = std::make_unique<MCTSNode>();
		chanceChild->isChanceNode = true;
		chanceChild->parent = child.get();
		chanceChild->board = child->board;
		chanceChild->rm = child->rm;
		chanceChild->players = child->players;
		chanceChild->currentPlayer = child->currentPlayer;
		chanceChild->tilesleftRiver = child->tilesleftRiver;
		chanceChild->tilesLeftNormal = child->tilesLeftNormal;

		int totalTiles = child->tilesLeftNormal + child->tilesleftRiver;
		int numSamples = std::min(tileSamples, totalTiles);
		if (numSamples == 0) {

			chanceChild->sampledTiles.clear();
		}
		else {
			for (int i = 0; i < numSamples; ++i) {
				bool river = child->tilesleftRiver > 0 && (i % 2 == 0);
				Tile sampled = sampleTile(river);
				chanceChild->sampledTiles.push_back(sampled);
			}
		}

		child->children.push_back(std::move(chanceChild));
		node->children.push_back(std::move(child));

		/*node->children.push_back(std::move(child));*/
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
	if (node->visits == 0) return std::numeric_limits<float>::infinity();

	float exploitation = node->totalValue / node->visits;
	float exploration = c * sqrt(log(node->parent->visits) / node->visits);

	static std::random_device rd;
	static std::mt19937 gen(rd());
	static std::normal_distribution<float> noise(0.0f, 0.02f);

	return exploitation + exploration + noise(gen);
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

void MCTSWithNN::placeMeepleGreedy(MCTSNode* node, Position pos, int placingPlayer) {
	if (!node->players[placingPlayer].hasMeeple()) {
		return;
	}

	int meepleCount = node->players[placingPlayer].getMeepleCount();
	int tilesLeft = node->tilesLeftNormal + node->tilesleftRiver;

	const Tile& placedTile = node->board.getTile(pos);
	std::set<std::pair<TileType, int>> visited;
	int bestSegId = -1;
	int bestSegIndex = -1;
	TileType bestType = TileType::Field;
	float bestScore = 0.0f;

	const auto& segs = placedTile.getSegments();

	for (int i = 0; i < static_cast<int>(segs.size()); ++i) {
		const Segment& seg = segs[i];

		if (seg.type == TileType::Crossroad || seg.type == TileType::River) {
			continue;
		}

		if (seg.type == TileType::Monastery) {
			auto meeples = node->rm.getMonasteryMeeples(pos);
			if (!meeples.empty()) {
				continue;
			}
			float score = scoreMeepleSegment(node, seg, pos);
			if (score > bestScore) {
				bestScore = score;
				bestSegId = -1;
				bestSegIndex = i;
				bestType = TileType::Monastery;
			}
			continue;
		}

		if (seg.id < 0) {
			continue;
		}

		int root = node->rm.getRegion(seg.type).getRoot(seg.id);
		auto key = std::make_pair(seg.type, root);
		if (visited.count(key)) {
			continue;
		}
		visited.insert(key);

		if (!node->rm.getRegion(seg.type).getMeeples(seg.id).empty()) {
			continue;
		}

		float score = scoreMeepleSegment(node, seg, pos);
		if (score > bestScore) {
			bestScore = score;
			bestSegId = seg.id;
			bestSegIndex = i;
			bestType = seg.type;
		}
	}

	float meepleThreshhold = 0.5f;
	if (meepleCount >= 5) {
		meepleThreshhold = 0.5f;
	}
	else if (meepleCount >= 3) {
		meepleThreshhold = 2.0f;
	}
	else {
		meepleThreshhold = 4.0f;
	}

	if (bestType == TileType::City) {
		meepleThreshhold -= 1.5f;
	}

	if (bestType == TileType::Monastery) {
		meepleThreshhold -= 0.5f;
	}

	if (bestType == TileType::Field) {
		meepleThreshhold += 2.0f;
	}

	if (tilesLeft < 10) {
		meepleThreshhold *= 0.5f;
	}

	if (bestScore < meepleThreshhold || bestSegIndex < 0) {
		return;
	}

	Meeple meeple(placingPlayer, tileTypeToMeepleType(bestType));

	if (bestType == TileType::Monastery) {
		node->rm.onMonasteryMeeplePlaced(pos, meeple);
		node->players[placingPlayer].placeMeeple();
	}
	else if (bestSegId >= 0) {
		node->rm.onMeeplePlaced(bestSegId, bestType, meeple);
		node->players[placingPlayer].placeMeeple();
	}

	node->meepleSegmentIndex = bestSegIndex;
}

float MCTSWithNN::scoreMeepleSegment(const MCTSNode* node, const Segment& seg, Position pos) const {
	ScoreCalculator calc(node->rm, node->board);

	switch (seg.type) {
	case TileType::City: {
		int tileCount = node->rm.getRegion(TileType::City).getTileCount(seg.id);
		int openEdges = node->rm.getRegion(TileType::City).getOpenEdges(seg.id);
		float score = static_cast<float>(tileCount) * 2.0f;

		if (openEdges <= 2 && tileCount >= 3) {
			score += 6.0f;
		}
		if (openEdges > 4) {
			score -= 4.0f;
		}
		return score;
	}
	case TileType::Road: {
		int tileCount = node->rm.getRegion(TileType::Road).getTileCount(seg.id);
		int openEdges = node->rm.getRegion(TileType::Road).getOpenEdges(seg.id);
		float score = static_cast<float>(tileCount) * 1.0f;
		if (openEdges <= 1) {
			score += 3.0f;
		}
		return score;
	}
	case TileType::Monastery: {
		auto result = calc.calcMonasteryScore(pos);
		return static_cast<float>(result.score);
	}
	case TileType::Field: {
		return 0.0f;
	}
	default:
		return 0.0f;
	}
}

NeuralTrainer* MCTSWithNN::getTrainer() const {
	return trainer;
}

FeatureExtractor* MCTSWithNN::getExtractor() const {
	return extractor;
}

const PlacementValidator& MCTSWithNN::getValidator() const {
	return validator;
}

int MCTSWithNN::getSimulations() const {
	return simulations;
}

float MCTSWithNN::evaluateChanceNode(MCTSNode* node) {
	if (!node->isChanceNode) return 0.0f;

	if (node->sampledTiles.empty()) {
		return finalScoreEvaluate(node);
	}

	float totalValue = 0.0f;
	for (const Tile& tile : node->sampledTiles) {
		Board boardCopy = node->board;
		RegionManager rmCopy = node->rm;
		std::vector<Player> playersCopy = node->players;

		MoveGenerator moveGen(validator);
		auto moves = moveGen.generateMoves(tile, boardCopy);

		if (moves.empty()) {
			int nextPlayer = (node->currentPlayer + 1) % 2;
			float value = neuralEvaluate(boardCopy, rmCopy, playersCopy, nextPlayer, *simDeck);
			totalValue += value;
			continue;
		}

		int randomIdx = rand() % moves.size();
		Move randomMove = moves[randomIdx];

		Tile rotated = tile;
		for (int i = 0; i < randomMove.rotation; ++i) rotated.rotate();

		rmCopy.onTilePlaced(rotated, randomMove.pos, boardCopy);
		boardCopy.setTile(randomMove.pos, rotated);

		int nextPlayer = (node->currentPlayer + 1) % 2;
		float value = neuralEvaluate(boardCopy, rmCopy, playersCopy, nextPlayer, *simDeck);
		totalValue += -value;
	}

	node->averageValue = totalValue / node->sampledTiles.size();
	return node->averageValue;
}