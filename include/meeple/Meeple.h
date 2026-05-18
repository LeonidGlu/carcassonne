#pragma once
#include "meeple/MeepleType.h"

class Meeple {
public:
	Meeple() : playerIndex(-1), type(MeepleType::Knight) {}

	Meeple(int playerIndex, MeepleType type);

	int getPlayer() const;
	MeepleType getMeepleType() const;

	void debug() const;

private:
	int playerIndex;
	MeepleType type;

};