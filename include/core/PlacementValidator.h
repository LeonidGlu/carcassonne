#pragma once
#include "Board.h"
#include "core/RiverValidator.h"

class PlacementValidator {
public:
	bool canPlace(const Tile& tile, Position pos, const Board& board) const;

private:
	RiverValidator riverValidator;

	bool hasNeighbor(Position pos, const Board& board) const;
	bool edgesMatch(const Tile& tile, Position pos, const Board& board) const;
	bool tileHasRiver(const Tile& tile) const;
};