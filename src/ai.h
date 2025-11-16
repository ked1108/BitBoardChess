#pragma once

#include "chess.h"

const int MAX_DEPTH = 4;
const int INFINITY_SCORE = 100000;
const int CHECKMATE_SCORE = 90000;

int evaluate_position(Board& board);
int negamax(Board& board, int depth, int alpha, int beta);
Move get_best_move(Board& board, int depth);
int get_current_evaluation(Board& board);
