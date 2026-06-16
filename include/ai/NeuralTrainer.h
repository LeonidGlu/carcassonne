#pragma once
#include "ai/ExperienceBuffer.h"
#include <string>
#include <vector>
#include <memory>

#define FANN_NO_DLL
#include <fann.h>

class NeuralTrainer {
public:
	NeuralTrainer();
	~NeuralTrainer();

	NeuralTrainer(const NeuralTrainer&) = delete;
	NeuralTrainer& operator=(const NeuralTrainer&) = delete;

	NeuralTrainer(NeuralTrainer&& other) noexcept;
	NeuralTrainer& operator=(NeuralTrainer&& other) noexcept;

	void createNetwork(unsigned int inputSize = 128, unsigned int hiddenSize = 64, unsigned int outputSize = 1);
	void train(const ExperienceBuffer& buffer, unsigned int epochs = 1000, size_t batchSize = 256, float leaarningRate = 0.01f);

	bool saveNetwork(const std::string& filename) const;
	bool loadNetwork(const std::string& filename);

	float predict(const std::vector<float>& state) const;

	bool isReady() const;

	std::unique_ptr<NeuralTrainer> cloneNetwork() const;

private:
	fann* network = nullptr;

	fann_train_data* createTrainData(const std::vector<Experience>& batch) const;
};