#pragma once
#include "Tile.h"
#include "TileData.h"
#include <string>

class TileFactory {
public:
	static Tile createDefault(const std::string& name);
	static Tile createRiver(const std::string& name);

private:
	static Tile createDefaultTile(const TileData& data);
	static const TileData& findDefaultData(const std::string& name);

	static Tile createRiverTile(const TileData& data);
	static const TileData& findRiverData(const std::string& name);
};