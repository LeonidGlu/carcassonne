#include "ai/ExperienceBuffer.h"
#include <numeric>
#include <fstream>
#include <iostream>

ExperienceBuffer::ExperienceBuffer(size_t capacity) : capacity(capacity), head(0), actualSize(0), buffer(capacity), rng(std::random_device{}()) {}

void ExperienceBuffer::add(const std::vector<float>& state, float reward) {
	add(Experience(state, reward));
}

void ExperienceBuffer::add(const Experience& exp) {
	buffer[head] = exp;
	head = (head + 1) % capacity;
	if (actualSize < capacity) {
		actualSize++;
	}
}

std::vector<Experience> ExperienceBuffer::sample(size_t batchSize) {
	if (isEmpty()) {
		return {};
	}

	batchSize = std::min(batchSize, actualSize);

	std::vector<size_t> indices(actualSize);
	std::iota(indices.begin(), indices.end(), 0);
	std::shuffle(indices.begin(), indices.end(), rng);
	indices.resize(batchSize);

	std::vector<Experience> batch;
	batch.reserve(batchSize);

	size_t startIdx = (head + capacity - actualSize) % capacity;
	for (size_t idx : indices) {
		size_t realIdx = (startIdx + idx) % capacity;
		batch.push_back(buffer[realIdx]);
	}

	return batch;
	 
}

void ExperienceBuffer::clear() {
	head = 0;
	actualSize = 0;
	buffer.clear();
	buffer.resize(capacity);
}

bool ExperienceBuffer::saveToFile(const std::string& filename) const {
	std::ofstream file(filename, std::ios::binary);

	if (!file.is_open()) {
		std::cerr << "ERROR: Cannot open " << filename << " for writing\n";
		return false;
	}


	file.write(reinterpret_cast<const char*>(&actualSize), sizeof(actualSize));

	size_t startIdx = (head + capacity - actualSize) % capacity;

	for (size_t i = 0; i < actualSize; ++i) {
		size_t realIdx = (startIdx + i) % capacity;
		const auto& exp = buffer[realIdx];
		size_t stateSize = exp.state.size();

		file.write(reinterpret_cast<const char*>(&stateSize), sizeof(stateSize));
		file.write(reinterpret_cast<const char*>(exp.state.data()), stateSize * sizeof(float));
		file.write(reinterpret_cast<const char*>(&exp.reward), sizeof(float));
	}

	return file.good();
}

bool ExperienceBuffer::loadFromFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "ERROR: Cannot open " << filename << " for reading\n";
        return false;
    }

    size_t savedSize;
    if (!file.read(reinterpret_cast<char*>(&savedSize), sizeof(savedSize))) {
        std::cerr << "ERROR: Failed to read buffer size from " << filename << "\n";
        return false;
    }

    if (savedSize > capacity * 2) {
        std::cerr << "ERROR: Saved size " << savedSize << " exceeds capacity "
            << capacity << " by too much. File may be corrupted.\n";
        return false;
    }

    if (savedSize > capacity) {
        std::cerr << "WARNING: File has " << savedSize << " examples, but capacity is "
            << capacity << ". Loading only " << capacity << "\n";
        savedSize = capacity;
    }

    clear();
    actualSize = savedSize;
    head = savedSize % capacity;

    for (size_t i = 0; i < savedSize; ++i) {
        size_t stateSize;
        if (!file.read(reinterpret_cast<char*>(&stateSize), sizeof(stateSize))) {
            std::cerr << "ERROR: Failed to read state size at index " << i << "\n";
            return false;
        }

        if (stateSize == 0) {
            std::cerr << "ERROR: State size is 0 at index " << i << "\n";
            return false;
        }
        if (stateSize > 10000) {
            std::cerr << "ERROR: State size " << stateSize << " is too large at index " << i << "\n";
            return false;
        }

        std::vector<float> state(stateSize);
        if (!file.read(reinterpret_cast<char*>(state.data()), stateSize * sizeof(float))) {
            std::cerr << "ERROR: Failed to read state data at index " << i << "\n";
            return false;
        }

        float reward;
        if (!file.read(reinterpret_cast<char*>(&reward), sizeof(reward))) {
            std::cerr << "ERROR: Failed to read reward at index " << i << "\n";
            return false;
        }

        if (reward < -1.1f || reward > 1.1f) {
            std::cerr << "WARNING: Suspicious reward value " << reward << " at index " << i
                << " (expected -1..1)\n";
        }

        buffer[i] = Experience(state, reward);
    }

    if (file.peek() != EOF) {
        std::cerr << "WARNING: Extra data after reading " << savedSize << " examples\n";
    }

    return true;
}

size_t ExperienceBuffer::size() const {
	return actualSize;
}

bool ExperienceBuffer::isEmpty() const {
	return actualSize == 0;
}

bool ExperienceBuffer::isFull() const {
	return actualSize >= capacity;
}

size_t ExperienceBuffer::getCapacity() const {
	return capacity;
}

std::vector<Experience> ExperienceBuffer::getAllSamples() const {
    std::vector<Experience> result;
    result.reserve(actualSize);

    size_t startIdx = (head + capacity - actualSize) % capacity;
    for (size_t i = 0; i < actualSize; ++i) {
        size_t realIdx = (startIdx + i) % capacity;
        result.push_back(buffer[realIdx]);
    }
    return result;
}