#include "ai/NeuralEvaluator.h"
#include <iostream>

NeuralEvaluator::NeuralEvaluator(const std::string& modelFile) : modelFile(modelFile) {
    trainer = std::make_unique<NeuralTrainer>();
    if (!trainer->loadNetwork(modelFile)) {
		std::cerr << "WARNING: NeuralEvaulator failed to load " << modelFile << "\n";
	}
}

NeuralEvaluator::NeuralEvaluator(std::unique_ptr<NeuralTrainer> existingTrainer, const std::string& modelFile) : trainer(std::move(existingTrainer)), modelFile(modelFile) {}

MoveEvalution NeuralEvaluator::evalute(const GameStateSnapshot& snapshot, const Tile& tile, const Move& move, int playerIndex) {
	MoveEvalution eval;
	eval.aiMove.move = move;

	if (!snapshot.isMoveLegal(tile, move)) {
		eval.isLegal = false;
		eval.score = -10000.0f;
		return eval;
	}
	eval.isLegal = true;

	if (!isReady()) {
		std::cerr << "WARNING: network not ready!\n";
		eval.score = 0.0f;
		return eval;
	}

	if (players == nullptr || deck == nullptr) {
		std::cerr << "WARNING: context not set! Call setContext() before evalute()\n";
		eval.score = 0.0f;
		return eval;
	}

    int nextPlayer = (playerIndex + 1) % static_cast<int>(players->size());

    auto analysis = analizeMove(snapshot, tile, move, nextPlayer);
    float predicted = -trainer->predict(analysis.features);
    float immediate = std::clamp(analysis.immediateScore / 20.0f, -1.0f, 1.0f);
    eval.score = 0.7f * predicted + 0.3f * immediate;
    eval.aiMove.score = eval.score;

    Tile rotatedTile = tile;
    for (int i = 0; i < move.rotation; ++i) {
        rotatedTile.rotate();
    }

    chooseMeepleSegment(snapshot, rotatedTile, move.pos, playerIndex, eval);
    return eval;

    /*float baseScore = 0.0f;
    if (hasCachedScore) {
        baseScore = cachedBaseScore;
    }
    else {
        int nextPlayer = (playerIndex + 1) % static_cast<int>(players->size());
        std::vector<float> features = extractor.extractFromSnapshot(snapshot, *players, nextPlayer, *deck);
        cachedBaseScore = -trainer.predict(features);
    }

    float immediate = static_cast<float>(snapshot.calculateImmediateScore(tile, move)) / 20.0f;
    eval.score = 0.7f * eval.score + 0.3f * std::clamp(immediate, -1.0f, 1.0f);
    eval.aiMove.score = eval.score;

    Tile rotatedTile = tile;
    for (int i = 0; i < move.rotation; ++i) {
        rotatedTile.rotate();
    }

    chooseMeepleSegment(snapshot, rotatedTile, move.pos, playerIndex, eval);

    return eval;*/
}

NeuralEvaluator::MoveAnalysis NeuralEvaluator::analizeMove(const GameStateSnapshot& snapshot, const Tile& tile, const Move& move, int playerIndex) const {
    MoveAnalysis result;

    Board boardCopy;
    RegionManager rmCopy;

    result.features = extractor.extractAfterMove(snapshot, *players, playerIndex, *deck, tile, move, &boardCopy, &rmCopy);

    if (!boardCopy.hasTile(move.pos)) {
        return result;
    }

    const Tile& placedTile = boardCopy.getTile(move.pos);
    ScoreCalculator tempCalc(rmCopy, boardCopy);
    int score = 0;
    std::set<std::pair<TileType, int>> visited;

    for (const Segment& seg : placedTile.getSegments()) {
        if (seg.type == TileType::City) {
            int root = rmCopy.getRegion(TileType::City).getRoot(seg.id);
            auto key = std::make_pair(TileType::City, root);
            if (visited.count(key)) {
                continue;
            }
            visited.insert(key);
            if (rmCopy.getRegion(TileType::City).isClosed(seg.id)) {
                score += tempCalc.calcCityScore(seg.id).score;
            }
        }
        else if (seg.type == TileType::Road) {
            int root = rmCopy.getRegion(TileType::Road).getRoot(seg.id);
            auto key = std::make_pair(TileType::Road, root);
            if (visited.count(key)) {
                continue;
            }
            visited.insert(key);
            if (rmCopy.getRegion(TileType::Road).isClosed(seg.id)) {
                score += tempCalc.calcRoadScore(seg.id).score;
            }
        }
        else if (seg.type == TileType::Monastery) {
            if (rmCopy.isMonasteryClosed(move.pos, boardCopy)) {
                score += tempCalc.calcMonasteryScore(move.pos).score;
            }
        }
    }

    result.immediateScore = static_cast<float>(score);
    return result;
}

void NeuralEvaluator::chooseMeepleSegment(const GameStateSnapshot& snapshot, const Tile& rotatedTile, Position pos, int playerIndex, MoveEvalution& eval) const {
	auto availableRegions = snapshot.getAvailableRegions(rotatedTile, pos);
	if (availableRegions.empty()) {
		return;
	}
    if (!players || !deck) {
        return;
    }

    int nextPlayer = (playerIndex + 1) % static_cast<int>(players->size());

    Board boardNoMeeple = snapshot.getBoard();
    RegionManager rmNoMeeple = snapshot.getRegion();
    Tile tileCopy = rotatedTile;
    rmNoMeeple.onTilePlaced(tileCopy, pos, boardNoMeeple);
    boardNoMeeple.setTile(pos, tileCopy);

    std::vector<float> noMeepleFeatures = extractor.extractFromBoardAndRM(boardNoMeeple, rmNoMeeple, *players, nextPlayer, *deck);
    float noMeepleScore = -trainer->predict(noMeepleFeatures);

    int bestSegIdx = -1;
    float bestScore = noMeepleScore;
    const auto& segs = rotatedTile.getSegments();
    for (const auto& seg : availableRegions) {
        if (seg.id < 0) {
            continue;
        }
        int segIdx = -1;
        for (int i = 0; i < static_cast<int>(segs.size()); ++i) {
            if (segs[i].type == seg.type) {
                segIdx = i;
                break;
            }
        }
        if (segIdx < 0) {
            continue;
        }

        Board boardCopy = boardNoMeeple;
        RegionManager rmCopy = rmNoMeeple;
        const Tile& placedTile = boardCopy.getTile(pos);
        int localSegID = -1;
        for (const auto& s : placedTile.getSegments()) {
            if (s.type == seg.type && s.id >= 0) {
                localSegID = s.id;
                break;
            }
        }
        if (localSegID < 0) {
            continue;
        }

        if (seg.type == TileType::River) {
            continue;
        }
        Meeple meeple(playerIndex, tileTypeToMeepleType(seg.type));
        if (seg.type == TileType::Monastery) {
            rmCopy.onMonasteryMeeplePlaced(pos, meeple);
        }
        else {
            rmCopy.onMeeplePlaced(localSegID, seg.type, meeple);
        }

        std::vector<float> features = extractor.extractFromBoardAndRM(boardCopy, rmCopy, *players, nextPlayer, *deck);
        float score = -trainer->predict(features);

        if (score > bestScore) {
            bestScore = score;
            bestSegIdx = segIdx;
        }
    }

    if (bestSegIdx >= 0) {
        eval.aiMove.segmentIndex = bestSegIdx;
    }

	/*int bestSegIdx = -1;
	float bestScore = -99999.0f;

	const auto& segs = rotatedTile.getSegments();

	for (const auto& seg : availableRegions) {
        if (seg.id < 0) {
            continue;
        }

		int segIdx = -1;
		for (int i = 0; i < static_cast<int>(segs.size()); ++i) {
			if (segs[i].type == seg.type) {
				segIdx = i;
				break;
			}
		}
		if (segIdx < 0) continue;

		float score = scoreMeepleSegment(snapshot, rotatedTile, seg, pos, playerIndex);

		if (score > bestScore) {
			bestScore = score;
			bestSegIdx = segIdx;
		}
	}

	constexpr float MEEPLE_THRESHOLD = 0.05f;
	if (bestSegIdx >= 0 && bestScore > MEEPLE_THRESHOLD) {
		eval.aiMove.segmentIndex = bestSegIdx;
	}*/

}

std::string NeuralEvaluator::getName() const {
	return "NeuralEvaluator";
}

std::unique_ptr<IEvaluator> NeuralEvaluator::clone() const {
    auto clonedTrainer = trainer->cloneNetwork();
    auto copy = std::make_unique<NeuralEvaluator>(std::move(clonedTrainer), modelFile);
    return copy;
}

bool NeuralEvaluator::isReady() const {
	return trainer->isReady();
}

void NeuralEvaluator::setContext(const std::vector<Player>& p, const Deck& d) {
	players = &p;
	deck = &d;
}

float NeuralEvaluator::scoreMeepleSegment(const GameStateSnapshot& snapshot, const Tile& rotatedTile, const Segment& seg, Position pos, int playerIndex) const {
    Board boardCopy = snapshot.getBoard();
    RegionManager tempRegions = snapshot.getRegion();

    Tile tileCopy = rotatedTile;
    tempRegions.onTilePlaced(tileCopy, pos, boardCopy);

    int localSegId = -1;
    for (const auto& s : tileCopy.getSegments()) {
        if (s.type == seg.type && s.id >= 0) {
            localSegId = s.id;
            break;
        }
    }
    
    if (localSegId < 0) {
        return 0.0f;
    }

    Meeple meeple(playerIndex, tileTypeToMeepleType(seg.type));

    if (seg.type == TileType::Monastery) {
        tempRegions.onMonasteryMeeplePlaced(pos, meeple);
    }
    else {
        tempRegions.onMeeplePlaced(seg.id, seg.type, meeple);
    }

    boardCopy.setTile(pos, tileCopy);
    ScoreCalculator tempCalc(tempRegions, boardCopy);

    float value = 0.0f;

    switch (seg.type) {
    case TileType::City: {
        auto result = tempCalc.calcCityScore(seg.id);
        int openEdges = tempRegions.getRegion(TileType::City).getOpenEdges(seg.id);
        int tileCount = tempRegions.getRegion(TileType::City).getTileCount(seg.id);
        value = static_cast<float>(result.score);
        if (openEdges <= 2 && tileCount >= 3) value += 4.0f;
        if (!result.isClosed && tileCount >= 6) value -= 3.0f;
        break;
    }
    case TileType::Road: {
        auto result = tempCalc.calcRoadScore(seg.id);
        int tileCount = tempRegions.getRegion(TileType::Road).getTileCount(seg.id);
        value = static_cast<float>(result.score);
        if (!result.isClosed && tileCount >= 5) value -= 2.0f;
        break;
    }
    case TileType::Monastery: {
        auto result = tempCalc.calcMonasteryScore(pos);
        value = static_cast<float>(result.score);
        if (result.score < 4) value -= 2.0f;
        break;
    }
    case TileType::Field: {
        int fieldScore = tempCalc.calcFieldScore(seg.id);
        value = static_cast<float>(fieldScore) * 0.5f;
        break;
    }
    default:
        value = 0.0f;
        break;
    }

    return value;
}

NeuralTrainer& NeuralEvaluator::getTrainer() {
    return *trainer;
}

const NeuralTrainer& NeuralEvaluator::getTrainer() const {
    return *trainer;
}

FeatureExtractor& NeuralEvaluator::getExtractor() {
    return extractor;
}

const FeatureExtractor& NeuralEvaluator::getExtractor() const {
    return extractor;
}