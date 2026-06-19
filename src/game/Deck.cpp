#include "game/Deck.h"

static const std::vector<std::pair<std::string, int>> DEFAULT_DECK = {
    { "DefaultTile1", 9 },
    { "DefaultTile2", 4 },
    { "DefaultTile3", 8 },
    { "DefaultTile4", 3 },
    { "DefaultTile5", 3 },
    { "DefaultTile6", 5},
    { "DefaultTile7", 1 },
    { "DefaultTile8", 1},
    { "DefaultTile9", 2 },
    { "DefaultTile10", 3 },
    { "DefaultTile11", 6 },
    { "DefaultTile12", 3 },
    { "DefaultTile13", 5 },
    { "DefaultTile14", 3 },
    { "DefaultTile15", 4 },
    { "DefaultTile16", 4 },
    { "DefaultTile17", 3 },
    { "DefaultTile18", 3 },
    { "DefaultTile19", 2 },
};

static const std::vector<std::pair<std::string, int>> RIVER_DECK = {
    //{ "StartRiver", 1 },
    { "RiverTile1", 1 },
    { "RiverTile2", 1 },
    { "RiverTile3", 1 },
    { "RiverTile4", 1 },
    { "RiverTile5", 1 },
    { "RiverTile6", 2 },
    { "RiverTile7", 1 },
    { "RiverTile8", 1 },
    { "EndRiver", 1 },
};

Deck::Deck() {
    for (auto& tile : DEFAULT_DECK) {
        for (int i = 0; i < tile.second; ++i) {
            tiles.push_back(TileFactory::createDefault(tile.first));
        }
    }
    shuffle();

    for (auto& tile : RIVER_DECK) {
        for (int i = 0; i < tile.second; ++i) {
            riverTiles.push_back(TileFactory::createRiver(tile.first));
        }
    }
    shuffleRiver();
}

Tile Deck::draw() {
    if (isEmpty()) {
        throw std::runtime_error("Deck is empty!");
    }
    return std::move(tiles[currentIndex++]);
}

Tile Deck::drawRiver() {
    if (isRiverEmpty()) {
        throw std::runtime_error("River deck is empty!");
    }
    return std::move(riverTiles[currentRiverIndex++]);
}

bool Deck::isEmpty() const {
    return currentIndex >= static_cast<int>(tiles.size());
}

bool Deck::isRiverEmpty() const {
    return currentRiverIndex >= static_cast<int>(riverTiles.size());
}

int Deck::remaining() const {
    return static_cast<int>(tiles.size()) - currentIndex;
}

int Deck::remainingRivers() const {
    return static_cast<int>(riverTiles.size()) - currentRiverIndex;
}

void Deck::shuffle() {
    std::random_device rd;
    std::mt19937 rng(rd());
    std::shuffle(tiles.begin(), tiles.end(), rng);
}

void Deck::shuffleRiver() {
    if (riverTiles.size() >= 3) {
        std::random_device rd;
        std::mt19937 rng(rd());
        std::shuffle(riverTiles.begin(), riverTiles.end() - 1, rng);
    }
}

Tile Deck::peekRandom(std::mt19937& rng, bool riverFase) const {
    if (riverFase) {
        if (isRiverEmpty()) {
            throw std::runtime_error("Cannot draw: river deck is empty!");
        }
        int remainingCount = remainingRivers();
        std::uniform_int_distribution<int> dist(0, remainingCount - 1);
        int offset = dist(rng);
        return riverTiles[currentRiverIndex + offset];
    }

    if (isEmpty()) {
        throw std::runtime_error("Cannot draw: deck is empty!");
    }
    int remainingCount = remaining();
    std::uniform_int_distribution<int> dist(0, remainingCount - 1);
    int offset = dist(rng);
    return tiles[currentIndex + offset];

}