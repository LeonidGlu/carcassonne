#pragma once
#include "core/Board.h"
#include "core/RegionManager.h"
#include "game/Player.h"
#include "core/MoveGenerator.h"
#include "tiles/Tile.h"
#include <vector>
#include <memory>

struct MCTSNode {
	Board board;
	RegionManager rm;
	std::vector<Player> players;
	Move move;
	Tile tile;
	bool hasTile = false;
	int tilesleftRiver = 0;
	int tilesLeftNormal = 0;
	int currentPlayer = 0;
	float totalValue = 0.0f;
	int visits = 0;
	int meepleSegmentIndex = -1;

	bool isChanceNode = false;
	std::vector<Tile> sampledTiles;
	float averageValue = 0.0f;


	MCTSNode* parent = nullptr;
	std::vector<std::unique_ptr<MCTSNode>> children;
	
	bool expanded = false;

	MCTSNode() = default;
	MCTSNode(const MCTSNode&) = delete;
	MCTSNode& operator=(const MCTSNode&) = delete;

	float getValue() const {
		return visits > 0 ? totalValue / visits : 0.0f;
	}

	bool isLeaf() const {
		return children.empty();
	}
};