#include "ai/MCTSEvaluator.h"

MCTSEvaluator::MCTSEvaluator(std::unique_ptr<NeuralTrainer> trainer, FeatureExtractor* extractor, const PlacementValidator& validator, int simulations)
    : trainer(std::move(trainer)), mcts(this->trainer.get(), extractor, validator, simulations) {
}

void MCTSEvaluator::setContext(const Board& board, const RegionManager& rm,
    const std::vector<Player>& players,
    const Deck& deck, int currentPlayer) {
    this->board = &board;
    this->rm = &rm;
    this->players = &players;
    this->deck = &deck;
    this->currentPlayer = currentPlayer;
}

MoveEvalution MCTSEvaluator::evalute(const GameStateSnapshot& snapshot, const Tile& tile, const Move& move, int playerIndex) {
    MoveEvalution eval;
    eval.aiMove.move = move;
    eval.isLegal = snapshot.isMoveLegal(tile, move);
    eval.score = 0.0f;
    return eval;
}

std::string MCTSEvaluator::getName() const {
    return "MCTS";
}

std::unique_ptr<IEvaluator> MCTSEvaluator::clone() const {
    auto clonedTrainer = trainer->cloneNetwork();

    return std::make_unique<MCTSEvaluator>(
        std::move(clonedTrainer),
        mcts.getExtractor(),
        mcts.getValidator(),
        mcts.getSimulations()
    );
}

AIMove MCTSEvaluator::search(const Board& board, const RegionManager& rm, const Tile& tile, const std::vector<Player>& players, const Deck& deck, int playerIndex) {
    return mcts.search(board, rm, tile, players, deck, playerIndex);
}