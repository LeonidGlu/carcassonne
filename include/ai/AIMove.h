#pragma once
#include "core/MoveGenerator.h"

struct AIMove {
	Move move;
	int segmentIndex = -1;
	float score = -99999.0f;

	AIMove() = default;

	explicit AIMove(const Move& move) : move(move) {}

	AIMove(const Move& move, int segIdx) : move(move), segmentIndex(segIdx) {}
};