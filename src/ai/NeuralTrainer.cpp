#include "ai/NeuralTrainer.h"
#include <iostream>
#include <stdexcept>

NeuralTrainer::NeuralTrainer() : network(nullptr) {}

NeuralTrainer::~NeuralTrainer() {
	if (network != nullptr) {
		fann_destroy(network);
		network = nullptr;
	}
}

NeuralTrainer::NeuralTrainer(NeuralTrainer&& other)noexcept : network(other.network) {
	other.network = nullptr;
}

NeuralTrainer& NeuralTrainer::operator=(NeuralTrainer&& other) noexcept {
	if (this != &other) {
		if (network) {
			fann_destroy(network);
		}
		network = other.network;
		other.network = nullptr;
	}

	return *this;
}

void NeuralTrainer::createNetwork(unsigned int inputSize, unsigned int hiddenSize, unsigned int outputSize) {
	if (network != nullptr) {
		fann_destroy(network);
		network = nullptr;
	}

	const unsigned int layers = 6;
	unsigned int layerSizes[6] = { inputSize, hiddenSize, hiddenSize / 2, hiddenSize / 4, hiddenSize / 8, outputSize };

	network = fann_create_standard_array(layers, layerSizes);
	if (network == nullptr) {
		throw std::runtime_error("Failed to create FANN network!");
	}

	fann_set_activation_function_hidden(network, FANN_ELLIOT_SYMMETRIC);
	fann_set_activation_function_output(network, FANN_LINEAR);
	fann_set_learning_rate(network, 0.001f);

	std::cout << "Network created: " << inputSize << " -> " << hiddenSize << " -> " << hiddenSize / 2 << " -> " << hiddenSize / 4 << " -> " << outputSize << "\n";
}

void NeuralTrainer::train(const ExperienceBuffer& buffer, unsigned int epochs, size_t batchSize, float learningRate) {
	if (!isReady()) {
		std::cerr << "ERROR! Network not ready!\n";
		return;
	}

	if (buffer.isEmpty()) {
		std::cerr << "ERROR! Buffer is empty!\n";
		return;
	}

	fann_set_learning_rate(network, learningRate);
	fann_set_training_algorithm(network, FANN_TRAIN_RPROP);
	std::cout << "Training on " << buffer.size() << " experience, epochs= " << epochs << " batchSize= " << batchSize << "\n";

	for (unsigned int epoch = 0; epoch < epochs; ++epoch) {
		auto batch = const_cast<ExperienceBuffer&>(buffer).sample(batchSize);
		fann_train_data* data = createTrainData(batch);
		if (!data) {
			continue;
		}

		fann_train_epoch(network, data);
		fann_destroy_train(data);

		if ((epoch + 1) % 100 == 0) {
			std::cout << "Epoch " << epoch + 1 << " MSE=" << fann_get_MSE(network) << "\n";
		}
	}
	std::cout << "Training done, MSE= " << fann_get_MSE(network) << "\n";

	/*auto batch = const_cast<ExperienceBuffer&>(buffer).sample(batchSize);
	fann_train_data* data = createTrainData(batch);

	if (data == nullptr) {
		std::cerr << "ERROR! Failed to create trained data\n";
		return;
	}

	fann_train_on_data(network, data, epochs, 100, 0.001f);

	float mse = fann_get_MSE(network);
	std::cout << "Training done, MSE= " << mse << "\n";
	fann_descale_train(network, data);*/
}

bool NeuralTrainer::saveNetwork(const std::string& filename) const {
	if (!isReady()) {
		std::cerr << "ERROR! Network not ready!\n";
		return false;
	}

	int result = fann_save(network, filename.c_str());
	if (result == -1) {
		std::cerr << "ERROR! failed to save network to " << filename << "\n";
		return false;
	}

	std::cout << "SUCCES! Network saved to " << filename << "\n";
	return true;
}

bool NeuralTrainer::loadNetwork(const std::string& filename) {
	if (network != nullptr) {
		fann_destroy(network);
		network = nullptr;
	}

	network = fann_create_from_file(filename.c_str());
	if (network == nullptr) {
		std::cerr << "ERROR! failed to load network from " << filename << "\n";
		return false;
	}

	std::cout << "SUCCES! Network loaded from " << filename << "\n";
	return true;
}

float NeuralTrainer::predict(const std::vector<float>& state) const {
	if (!isReady()) {
		std::cerr << "ERROR! Network not ready!\n";
		return 0.0f;
	}

	std::vector<fann_type> input(state.size());
	for (size_t i = 0; i < state.size(); ++i) {
		input[i] = static_cast<fann_type>(state[i]);
	}

	fann_type* output = fann_run(network, input.data());
	if (output == nullptr) {
		std::cerr << "ERROR! fann_run returned nullptr!\n";
		return 0.0f;
	}

	return static_cast<float>(output[0]);
}

bool NeuralTrainer::isReady() const {
	return network != nullptr;
}

std::unique_ptr<NeuralTrainer> NeuralTrainer::cloneNetwork() const {
	auto copy = std::make_unique<NeuralTrainer>();
	if (network) {
		copy->network = fann_copy(network);
	}
	return copy;
}

fann_train_data* NeuralTrainer::createTrainData(const std::vector<Experience>& batch) const {
	if (batch.empty()) return nullptr;

	unsigned int numData = static_cast<unsigned int>(batch.size());
	unsigned int inputSize = static_cast<unsigned int>(
		batch[0].state.size());
	unsigned int outputSize = 1;

	fann_train_data* data = fann_create_train(
		numData, inputSize, outputSize);

	if (data == nullptr) {
		std::cerr << "ERROR: failed to create train data\n";
		return nullptr;
	}

	for (unsigned int i = 0; i < numData; ++i) {
		for (unsigned int j = 0; j < inputSize; ++j) {
			data->input[i][j] = static_cast<fann_type>(
				batch[i].state[j]);
		}
		data->output[i][0] = static_cast<fann_type>(
			batch[i].reward);
	}

	return data;
}