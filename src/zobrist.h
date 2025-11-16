#pragma once

#include "board.h"
#include "chess.h"

// Zobrist hash keys
extern U64 ZOBRIST_PIECES[6][2][64];  // [piece][color][square]
extern U64 ZOBRIST_ENPASSANT[64];
extern U64 ZOBRIST_CASTLE[16];
extern U64 ZOBRIST_SIDE;

void init_zobrist();
U64 compute_hash(Board& board);
