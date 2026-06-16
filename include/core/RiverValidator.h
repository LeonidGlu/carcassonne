#pragma once
#include "core/Board.h"
#include "tiles/Tile.h"
#include "common/Direction.h"
#include <vector>

class RiverValidator {
public:
	bool canPlaceRiver(const Tile& tile, Position pos, const Board& board) const;

private:
	bool hasNeighbor(Position pos, const Board& board) const;
	bool edgesRiverMatch(const Tile& tile, Position pos, const Board& board) const;
};