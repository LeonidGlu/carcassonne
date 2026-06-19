#pragma once
#include "tiles/TileFactory.h"
#include <vector>
#include <string>
#include <random>
#include <algorithm>

class Deck {
public:
	Deck();
		
	Tile draw();
	Tile drawRiver();

	bool isEmpty() const;
	bool isRiverEmpty() const;

	int remainingRivers() const;
	int remaining() const;

	Tile peekRandom(std::mt19937& rng, bool riverFase = false) const;

private:
	std::vector<Tile> tiles;
	std::vector<Tile> riverTiles;
	int currentIndex = 0;
	int currentRiverIndex = 0;

	void shuffle();
	void shuffleRiver();
};