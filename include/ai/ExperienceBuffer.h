#pragma once
#include <vector>
#include <random>
#include <algorithm>
#include <string>

struct Experience {
	std::vector<float> state;
	float reward;

	Experience() : reward(0.0f) {}
	Experience(const std::vector<float>& s, float r) : state(s), reward(r) {}
};

class ExperienceBuffer {
public:
	explicit ExperienceBuffer(size_t capacity = 4000000);

	void add(const std::vector<float>& state, float reward);
	void add(const Experience& exp);

	std::vector<Experience> sample(size_t batchSize);
	std::vector<Experience> getAllSamples() const;
	
	size_t size() const;
	bool isEmpty() const;
	bool isFull() const;
	size_t getCapacity() const;

	void clear();


	bool saveToFile(const std::string& filename) const;
	bool loadFromFile(const std::string& filename);

private:
	size_t capacity;
	size_t head;
	size_t actualSize;
	std::vector<Experience> buffer;
	mutable std::mt19937 rng;

};