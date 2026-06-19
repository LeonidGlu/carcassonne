#pragma once
#include "core/GameState.h"
#include "game/Deck.h"
#include "game/Player.h"
#include "render/Render.h"
#include "core/MoveGenerator.h"
#include "tiles/TileFactory.h"
#include "ai/NeuralEvaluator.h"
#include "ai/HeuristicEvaulator.h"
#include "ai/MCTSWithNN.h"
#include "ai/AIMove.h"
#include <vector>
#include <string>
#include <iostream>
#include <stdexcept>

enum class PlayerType {
	Human,
	NeuralAI,
	HeuristicAI,
	MCTSAI
};

class Game {
public:
	explicit Game(int playerCount);

	void run();

	void setPlayerType(int playerIndex, PlayerType pType);
	void loadNeuralModel(const std::string& modelFile);

private:
	GameState gameState;
	Deck deck;
	std::vector<Player> players;
	std::vector<PlayerType> playerTypes;
	Render render;
	int currentPlayer = 0;
	std::unique_ptr<NeuralEvaluator> neuralEvaluator;

	void placeStartTile();

	void playTurn();
	void playRiverTurn();
	void nextPlayer();
	void endGame();

	void calcFinalScores();

	Move getPlayerMove(const Tile& tile);
	Move getHumanMove(const Tile& tile);
	AIMove getHeuristicAIMove(const Tile& tile);
	AIMove getNeuralAIMove(const Tile& tile);
	AIMove getMCTSAIMove(const Tile& tile);

	int askRotation() const;
	Move askPosition(const std::vector<Move>& moves) const;

	void processClosedRegions(const std::vector<ClosedRegion>& closedRegions);
	void handleHumanMeeple(const Tile& tile, Position pos);
	void handleAIMeeple(const Tile& tile, Position pos, int segmentIndex);
	int askMeeple(const std::vector<Segment>& regions) const;
	void renderMeepleInfo() const;

	void renderCurrentBoard(const std::vector<Player>& players) const;

	Player& currentPlayerRef();

	bool isCurrentPlayerAI();

};