#include "game/Game.h"

Game::Game(int playerCount) {
	if (playerCount < 2 || playerCount > 5) {
		throw std::invalid_argument("The number of players should be between 2 and 5!");
	}

	for (int i = 0; i < playerCount; ++i) {
		std::cout << "Enter the player's name " << (i + 1) << ": ";
		std::string name;
		std::cin >> name;
		players.emplace_back(name);
		playerTypes.push_back(PlayerType::Human);
	}
}

void Game::setPlayerType(int playerIndex, PlayerType pType) {
	playerTypes[playerIndex] = pType;
}

void Game::loadNeuralModel(const std::string& modelFile) {
	neuralEvaluator = std::make_unique<NeuralEvaluator>(modelFile);

	if(neuralEvaluator && !neuralEvaluator->isReady()) {
		std::cerr << "Warning: Neural model not ready after loading\n";
	}
}

void Game::run() {
	placeStartTile();

	while (!deck.isRiverEmpty()) {
		playRiverTurn();
		nextPlayer();
	}

	while (!deck.isEmpty()) {
		playTurn();
		nextPlayer();
	}

	endGame();
}

void Game::placeStartTile() {
	Tile startTile = TileFactory::createRiver("StartRiver");

	std::vector<ClosedRegion> closedRegion;
	gameState.placeTile(startTile, { 0, 0 });
	render.renderBoard(gameState.getBoard());
}

void Game::playTurn() {
	Player& player = currentPlayerRef();

	if (!isCurrentPlayerAI()) {
		renderCurrentBoard(players);
	}

	std::cout << "--------------------------\n";
	std::cout << (isCurrentPlayerAI() ? "[AI] " : "")
		<< player.getName() << "'s turn\n";
	std::cout << "Tiles remaining: " << deck.remaining() << "\n";
	std::cout << "--------------------------\n";

	Tile tile = deck.draw();

	if (!isCurrentPlayerAI()) {
		render.renderTile(tile);
	}

	PlayerType pType = playerTypes[currentPlayer];
	Position placedPos = { 0,0 };
	if (pType == PlayerType::Human) {
		Move move = getHumanMove(tile);
		placedPos = move.pos;
		for (int i = 0; i < move.rotation; ++i) {
			tile.rotate();
		}

		if (!gameState.placeTile(tile, move.pos)) {
			std::cout << "Error! Can't place tile\n";
			return;
		}

		handleHumanMeeple(gameState.getBoard().getTile(move.pos), move.pos);
	}
	else {
		AIMove aiMove;
		if (pType == PlayerType::NeuralAI) {
			aiMove = getNeuralAIMove(tile);
		}
		else if (pType == PlayerType::MCTSAI) {
			aiMove = getMCTSAIMove(tile);
		}
		else {
			aiMove = getHeuristicAIMove(tile);
		}

		placedPos = aiMove.move.pos;

		Tile rotatedTile = tile;
		for (int i = 0; i < aiMove.move.rotation; ++i) {
			rotatedTile.rotate();
		}

		if (!gameState.placeTile(rotatedTile, aiMove.move.pos)) {
			std::cout << "Error! Can't place tile\n";
			return;
		}

		std::cout << (pType == PlayerType::NeuralAI ? "[NeuralAI]" : pType == PlayerType::MCTSAI ? "[MCTSAI]" : "[HeuristicAI]") << " placed at (" << aiMove.move.pos.x << "," << aiMove.move.pos.y << ")" << " rot=" << aiMove.move.rotation << "\n";
		handleAIMeeple(gameState.getBoard().getTile(aiMove.move.pos), aiMove.move.pos, aiMove.segmentIndex);
	}

	std::vector<ClosedRegion> closed = gameState.checkAndCloseRegions(placedPos);
	processClosedRegions(closed);

	if (!isCurrentPlayerAI()) {
		renderCurrentBoard(players);
	}
}

void Game::playRiverTurn() {
	Player& player = currentPlayerRef();

	if (!isCurrentPlayerAI()) {
		renderCurrentBoard(players);
	}

	std::cout << "--------------------------\n";
	std::cout << (isCurrentPlayerAI() ? "[AI] " : "")
		<< player.getName() << "'s turn\n";
	std::cout << "Tiles remaining: " << deck.remaining() << "\n";
	std::cout << "--------------------------\n";

	Tile tile = deck.drawRiver();

	if (!isCurrentPlayerAI()) {
		render.renderTile(tile);
	}

	PlayerType pType = playerTypes[currentPlayer];
	Position placedPos = { 0,0 };
	if (pType == PlayerType::Human) {
		Move move = getHumanMove(tile);
		placedPos = move.pos;
		for (int i = 0; i < move.rotation; ++i) {
			tile.rotate();
		}

		if (!gameState.placeTile(tile, move.pos)) {
			std::cout << "Error! Can't place tile\n";
			return;
		}

	}
	else {
		AIMove aiMove;
		if (pType == PlayerType::NeuralAI) {
			aiMove = getNeuralAIMove(tile);
		}
		else if (pType == PlayerType::MCTSAI) {
			aiMove = getMCTSAIMove(tile);
		}
		else {
			aiMove = getHeuristicAIMove(tile);
		}
		placedPos = aiMove.move.pos;

		Tile rotatedTile = tile;
		for (int i = 0; i < aiMove.move.rotation; ++i) {
			rotatedTile.rotate();
		}

		if (!gameState.placeTile(rotatedTile, aiMove.move.pos)) {
			std::cout << "Error! Can't place tile\n";
			return;
		}

		std::cout << (pType == PlayerType::NeuralAI ? "[NeuralAI]" : "[HeuristicAI]") << " placed at (" << aiMove.move.pos.x << "," << aiMove.move.pos.y << ")" << " rot=" << aiMove.move.rotation << "\n";
	}

	std::vector<ClosedRegion> closed = gameState.checkAndCloseRegions(placedPos);
	processClosedRegions(closed);

	if (!isCurrentPlayerAI()) {
		renderCurrentBoard(players);
	}

}

Move Game::getHumanMove(const Tile& tile) {
	while (true) {
		int rotation = askRotation();

		Tile rotatedTile = tile;
		for (int i = 0; i < rotation; ++i) {
			rotatedTile.rotate();
		}

		std::vector<Move> moves =
			gameState.getValidPositions(rotatedTile);

		if (moves.empty()) {
			std::cout << "No valid moves for this rotation.\n"
				<< "Try another rotation.\n";
			continue;
		}

		render.renderBoardWithMoves(gameState.getBoard(), moves);
		render.renderTile(rotatedTile);

		Move selected = askPosition(moves);
		selected.rotation = rotation;
		return selected;
	}
}

AIMove Game::getHeuristicAIMove(const Tile& tile) {
	GameStateSnapshot snapshot(gameState);
	const auto& moves = snapshot.getValidMoves(tile);

	if (moves.empty()) {
		return AIMove{ {0,0}, 0 };
	}

	HeuristicEvaulator evaluator;
	AIMove bestAIMove(moves[0]);
	float bestScore = -99999.0f;

	for (const auto& move : moves) {
		auto eval = evaluator.evalute(snapshot, tile, move, currentPlayer);
		if (eval.isLegal && eval.score > bestScore) {
			bestScore = eval.score;
			bestAIMove = eval.aiMove;
		}
	}

	return bestAIMove;
}

AIMove Game::getNeuralAIMove(const Tile& tile) {
	if (!neuralEvaluator || !neuralEvaluator->isReady()) {
		std::cerr << "WARNING: NeuralEvaluator not ready!" << " Falling back to heuristic.\n";
		return getHeuristicAIMove(tile);
	}

	neuralEvaluator->setContext(players, deck);
	GameStateSnapshot snapshot(gameState);
	const auto& moves = snapshot.getValidMoves(tile);

	if (moves.empty()) {
		return AIMove{ {0,0}, 0 };
	}

	AIMove bestAIMove(moves[0]);
	float bestScore = -99999.0f;

	for (const auto& move : moves) {
		auto eval = neuralEvaluator->evalute(snapshot, tile, move, currentPlayer);
		if (eval.isLegal && eval.score > bestScore) {
			bestScore = eval.score;
			bestAIMove = eval.aiMove;
		}
	}

	return bestAIMove;
}

AIMove Game::getMCTSAIMove(const Tile& tile) {
	if (!neuralEvaluator || !neuralEvaluator->isReady()) {
		std::cerr << "WARNING: MCTS requires neural network! Falling back to heuristic.\n";
		return getHeuristicAIMove(tile);
	}
	MCTSWithNN mcts(&neuralEvaluator->getTrainer(), &neuralEvaluator->getExtractor(), gameState.getValidator(), 100);
	AIMove bestMove = mcts.search(gameState.getBoard(), gameState.getRegionManager(), tile, players, deck, currentPlayer);

	if (bestMove.move.pos.x == 0 && bestMove.move.pos.y == 0 && bestMove.move.rotation == 0) {
		return getHeuristicAIMove(tile);
	}

	return bestMove;
}

void Game::nextPlayer() {
	currentPlayer = (currentPlayer + 1) % static_cast<int>(players.size());
}

void Game::endGame() {
	calcFinalScores();

	std::cout << "--------------------------\n";
	std::cout << "GAME OVER\n";
	std::cout << "--------------------------\n";

	renderCurrentBoard(players);

	int maxScore = -1;
	std::vector<std::string> winners;
	for (const auto& player : players) {
		if (player.getScore() > maxScore) {
			maxScore = player.getScore();
			winners.clear();
			winners.push_back(player.getName());
		}
		else if (maxScore == player.getScore()) {
			winners.push_back(player.getName());
		}
	}

	if (winners.size() == 1) {
		std::cout << "\nWinner: " << winners[0] << " with " << maxScore << " points\n";
	}
	else {
		std::cout << "\nA draw between: ";
		for (size_t i = 0; i < winners.size(); ++i) {
			std::cout << winners[i] << " ";
		}
		std::cout << "with " << maxScore << " points\n";
	}
}

void Game::calcFinalScores() {
	std::cout << "\n---- FINAL SCORES ----\n";
	
	const RegionManager& rm = gameState.getRegionManager();
	const Board& board = gameState.getBoard();

	std::vector<ClosedRegion> finalRegions;
	std::set<std::pair<TileType, int>> processedRoots;

	for (const auto& tiles : board.getAllTiles()) {
		for (const Segment& seg : tiles.second.getSegments()) {
			if (seg.id < 0) {
				continue;
			}
			if (seg.type == TileType::Crossroad) {
				continue;
			}

			if (seg.type == TileType::Monastery) {
				std::vector<Meeple> meeples = rm.getMonasteryMeeples(tiles.first);
				
				if (meeples.empty()) {
					continue;
				}

				ScoreResult result = gameState.getScoreCalc().calcMonasteryScore(tiles.first);
				finalRegions.push_back({ result.score, meeples });
				continue;
			}

			int root = rm.getRegion(seg.type).getRoot(seg.id);
			auto key = std::make_pair(seg.type, root);
			if (processedRoots.count(key)) {
				continue;
			}
			processedRoots.insert(key);

			std::vector<Meeple> meeples = rm.getMeeples(seg.id, seg.type);
			if (meeples.empty()) {
				continue;
			}

			int score = 0;
			if (seg.type == TileType::City) {
				score = gameState.getScoreCalc().calcCityScore(seg.id).score;
			}
			else if (seg.type == TileType::Road) {
				score = gameState.getScoreCalc().calcRoadScore(seg.id).score;
			}
			else if (seg.type == TileType::Field) {
				score = gameState.getScoreCalc().calcFieldScore(seg.id);
			}

			if (score == 0) {
				continue;
			}
			finalRegions.push_back({ score, meeples });
		}
	}
	processClosedRegions(finalRegions);
}

Move Game::getPlayerMove(const Tile& tile) {
	return getHumanMove(tile);
}

int Game::askRotation() const {
	std::cout << "Choose a rotation:\n"
		<< "0 - no rotation\n"
		<< "1 - 90 degree rotation\n"
		<< "2 - 180 degree rotation\n"
		<< "3 - 270 degree rotation\n"
		<< "Your choose: ";

	int rotation;
	while (true) {
		if (std::cin >> rotation && rotation >= 0 && rotation <= 3) {
			break;
		}
		std::cout << "Incorrect input\nEnter 0, 1, 2 or 3: ";
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	}

	return rotation;
}

Move Game::askPosition(const std::vector<Move>& moves) const {
	std::cout << "\nSelect the move number (0-" << moves.size() - 1 << "): ";

	int choose;
	while (true) {
		if (std::cin >> choose && choose >= 0 && choose < static_cast<int>(moves.size())) {
			break;
		}
		std::cout << "Incorrect input\nEnter a number from 0 to " << moves.size() - 1 << ": ";
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	}

	return moves[choose];
}

void Game::processClosedRegions(const std::vector<ClosedRegion>& closedRegions) {
	for (const ClosedRegion& region : closedRegions) {
		if (region.meeples.empty()) {
			continue;
		}
		std::unordered_map<int, int> meepleCount;
		for (const Meeple& meeple : region.meeples) {
			meepleCount[meeple.getPlayer()]++;
		}

		int maxCount = 0;
		for (auto& i : meepleCount) {
			maxCount = std::max(maxCount, i.second);
		}

		for (auto& i : meepleCount) {
			if (i.second == maxCount) {
				players[i.first].addScore(region.score);
				std::cout << players[i.first].getName() << " scored " << region.score << " points!\n";
			}
		}

		for (const Meeple& meeple : region.meeples) {
			players[meeple.getPlayer()].returnMeeple();
		}
	}
}

void Game::handleHumanMeeple(const Tile& tile, Position pos) {
	Player& player = currentPlayerRef();

	if (!player.hasMeeple()) {
		std::cout << "You have no meeples left!\n";
		return;
	}

	std::vector<Segment> regions = gameState.getAvailableRegions(tile);

	if (regions.empty()) {
		std::cout << "No available regions for meeple!\n";
		return;
	}

	std::cout << "\n----- PLACE MEEPLE -----\n";
	std::cout << "Availabble regions:\n";
	for (size_t i = 0; i < regions.size(); ++i) {
		std::cout << "[" << i << "] - " << regions[i].type << "\n";
	}

	std::cout << "[" << regions.size() << "] - Skip\n";

	int choise = askMeeple(regions);

	if (choise == static_cast<int>(regions.size())) {
		std::cout << "Skipped meeple placement!\n";
		return;
	}

	player.placeMeeple();
	gameState.placeMeeple(regions[choise], pos, currentPlayer);
	std::cout << "Meeple placed!\n";
}

void Game::handleAIMeeple(const Tile& tile, Position pos, int segmentIndex) {
	Player& player = currentPlayerRef();

	if (!player.hasMeeple()) {
		return;
	}
	if (segmentIndex < 0) {
		return;
	}

	const auto& segs = tile.getSegments();
	if (segmentIndex >= static_cast<int>(segs.size())) {
		return;
	}

	TileType targetType = segs[segmentIndex].type;
	for (const auto& seg : tile.getSegments()) {
		if (seg.type == targetType && seg.id >= 0) {
			gameState.placeMeeple(seg, pos, currentPlayer);
			player.placeMeeple();
			
			std::cout << "[AI] Placed meeple on " << seg.type << "\n";
			break;
		}
	}
}

int Game::askMeeple(const std::vector<Segment>& regions) const {
	int choose;

	std::cout << "Yout choise (0 - " << regions.size() << "): ";

	while (true) {
		if (std::cin >> choose && choose >= 0 && choose <= static_cast<int>(regions.size())) {
			break;
		}
		std::cout << "Incorrect input\nEnter a number from 0 to " << regions.size() << ": ";
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	}

	return choose;
}

void Game::renderMeepleInfo() const {
	const Board& board = gameState.getBoard();
	const RegionManager& rm = gameState.getRegionManager();

	std::cout << "\n----- MEEPLES -----\n";
	std::set<std::pair<TileType, int>> visited;

	for (const auto& tile : board.getAllTiles()) {
		for (const Segment& seg : tile.second.getSegments()) {
			if (seg.id < 0) {
				continue;
			}
			if (seg.type == TileType::Crossroad) {
				continue;
			}

			int root = rm.getRegion(seg.type).getRoot(seg.id);
			auto key = std::make_pair(seg.type, root);
			if (visited.count(key)) {
				continue;
			}

			visited.insert(key);

			auto meeples = rm.getMeeples(seg.id, seg.type);
			if (meeples.empty()) {
				continue;
			}
			
			render.renderMeepleInfo(seg.type, tile.first, meeples, players);
		}
	}
}

void Game::renderCurrentBoard(const std::vector<Player>& players) const {
	render.clearScreen();
	render.renderBoard(gameState.getBoard());
	renderMeepleInfo();
	render.renderScores(players);
}

Player& Game::currentPlayerRef() {
	return players[currentPlayer];
}

bool Game::isCurrentPlayerAI() {
	return playerTypes[currentPlayer] != PlayerType::Human;
}