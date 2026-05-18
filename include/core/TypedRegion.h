#pragma once
#include "graph/Graph.h"
#include "graph/UnionFind.h"
#include "meeple/Meeple.h"
#include <unordered_map>

struct RegionInfo {
	int openEdges = 0;
	int tileCount = 0;
};

struct UniteResult {
	int oldRootA;
	int oldRootB;
	int newRoot;
	bool merged;
};

class TypedRegion {
public:
	int addElement();
	UniteResult unite(int idA, int idB);

	bool isClosed(int segmentID) const;

	int getTileCount(int segmentID) const;
	int getOpenEdges(int segmentID) const;
	int getRoot(int segmentID) const;
	const Graph& getGraph() const;

	void addOpenEdges(int segmentID);
	void removeOpenEdges(int segmentID);
	void incrementTileCount(int segmentID);

	void addMeeple(int segmentID, Meeple meeple);
	std::vector<Meeple> getMeeples(int segmentID) const;
	std::vector<Meeple> getMeeplesByRoot(int root) const;
	void clearMeeples(int segmentID);

	std::vector<int> getAllRoots() const;

	void debug(const std::string& name = "") const;

private:
	UnionFind uf;
	Graph graph;
	std::unordered_map<int, RegionInfo> regions;
	std::unordered_map<int, std::vector<Meeple>> meeples;

	void transferMeeples(int from, int to);

};