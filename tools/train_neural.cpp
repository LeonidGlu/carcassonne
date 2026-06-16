#include "ai/NeuralTrainer.h"
#include "ai/ExperienceBuffer.h"
#include "ai/FeatureExtractor.h"
#include <iostream>
#include <string>
#include <chrono>

int main() {
	std::string datasetFile;
	std::cout << "Enter dataset filename: ";
	std::cin >> datasetFile;

	ExperienceBuffer buffer;
	if (!buffer.loadFromFile(datasetFile)) {
		std::cerr << "ERROR! Failed to load dataset!!\n";
		return 1;
	}

	std::cout << "Loaded " << buffer.size() << " experiences\n";
	if (buffer.isEmpty()) {
		std::cerr << "ERROR! Dataset is empty!\n";
		return 1;
	}

	std::cout << "\n--- Training parameters ---\n";

	unsigned int hiddenSize;
	std::cout << "Hidden layer size (default 64): ";
	std::cin >> hiddenSize;
	if (hiddenSize == 0) {
		hiddenSize = 64;
	}
	unsigned int epochs;
	std::cout << "Epochs (default 1000): ";
	std::cin >> epochs;
	if (epochs == 0) {
		epochs = 1000;
	}

	size_t batchSize;
	std::cout << "Batch size (default 256): ";
	std::cin >> batchSize;
	if (batchSize == 0) {
		batchSize = 2048;
	}

	float learningRate;
	std::cout << "Learning rate (default 0.01): ";
	std::cin >> learningRate;
	if (learningRate <= 0.0f) {
		learningRate = 0.01f;
	}

	std::string modelFile;
	std::cout << "Output model filename (default model.net): ";
	std::cin >> modelFile;
	if (modelFile.empty()) {
		modelFile = "data/models/model.net";
	}

	std::cout << "\n--- Creating Network ---\n";
	NeuralTrainer trainer;
	trainer.createNetwork(FeatureExtractor::FEATURE_COUNT, hiddenSize, 1);

	std::cout << "--- Starting Training ---\n";
	auto start = std::chrono::high_resolution_clock::now();

	trainer.train(buffer, epochs, batchSize, learningRate);
	auto end = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);

	std::cout << "Training time: " << duration.count() << " seconds\n";

	std::cout << "\n--- Saving Model ---\n";
	if (!trainer.saveNetwork(modelFile)) {
		std::cerr << "ERROR: Failed to save model!\n";
		return 1;
	}

	std::cout << "\n--- Testing Network ---\n";

	auto batch = buffer.sample(5);
	std::cout << "Sample predictions:\n";
	std::cout << std::string(40, '-') << "\n";

	for (size_t i = 0; i < batch.size(); ++i) {
		float predicted = trainer.predict(batch[i].state);
		float actual = batch[i].reward;
		float error = std::abs(predicted - actual);

		std::cout << "Sample " << i + 1 << ":" << "  actual=" << actual << "  predicted=" << predicted << "  error=" << error << "\n";
	}

	std::cout << std::string(40, '-') << "\n";
	std::cout << "\n========================================\n";
	std::cout << "   Training Complete!\n";
	std::cout << "========================================\n";
	std::cout << "Model saved to: " << modelFile << "\n";
	std::cout << "Use this model in game with NeuralEvaluator\n\n";

	return 0;

}