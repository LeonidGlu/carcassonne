#include "tiles/TileFactory.h"

Tile TileFactory::createDefault(const std::string& name) {
	return createDefaultTile(findDefaultData(name));
}

Tile TileFactory::createDefaultTile(const TileData& data) {
	std::vector<Segment> segments;
	segments.reserve(data.segTypes.size());

	for (TileType type : data.segTypes) {
		segments.emplace_back(type);
	}

	return Tile(segments, data.posToSeg);
}

const TileData& TileFactory::findDefaultData(const std::string& name) {
	for (const auto& data : DEFAULT_TILES) {
		if (data.name == name) {
			return data;
		}
	}
	throw std::invalid_argument("Unknown tile: " + name);
}

Tile TileFactory::createRiver(const std::string& name) {
	return createRiverTile(findRiverData(name));
}

Tile TileFactory::createRiverTile(const TileData& data) {
	std::vector<Segment> segments;
	segments.reserve(data.segTypes.size());

	for (TileType type : data.segTypes) {
		segments.emplace_back(type);
	}

	return Tile(segments, data.posToSeg);
}

const TileData& TileFactory::findRiverData(const std::string& name) {
	for (const auto& data : RIVER_TILES) {
		if (data.name == name) {
			return data;
		}
	}
	throw std::invalid_argument("Unknown tile: " + name);
}