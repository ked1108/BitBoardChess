#pragma once

#include "board.h"

// Attack tables for leaping pieces
extern U64 KNIGHT_ATTACKS[64];
extern U64 KING_ATTACKS[64];
extern U64 PAWN_ATTACKS[2][64]; // [color][square]

// Magic bitboard structures
struct MagicEntry {
    U64 mask;      // Relevant occupancy mask
    U64 magic;     // Magic number
    U64* attacks;  // Pointer to attack table
    int shift;     // Shift amount (64 - bits)
};

extern MagicEntry ROOK_MAGICS[64];
extern MagicEntry BISHOP_MAGICS[64];

// Initialization functions
void init_leaper_attacks();
void init_sliders_attacks();

// Attack generation for leapers
U64 generate_knight_attacks(int square);
U64 generate_king_attacks(int square);
U64 generate_pawn_attacks(int square, int color);

// Sliding piece attack generation (on-the-fly)
U64 generate_rook_attacks_otf(int square, U64 blockers);
U64 generate_bishop_attacks_otf(int square, U64 blockers);

// Magic bitboard helpers
U64 set_occupancy(int index, int bits_in_mask, U64 attack_mask);
U64 find_magic_number(int square, int relevant_bits, int is_bishop);

// Fast lookup using magic bitboards
inline U64 get_rook_attacks(int square, U64 occupancy) {
    occupancy &= ROOK_MAGICS[square].mask;
    occupancy *= ROOK_MAGICS[square].magic;
    occupancy >>= ROOK_MAGICS[square].shift;
    return ROOK_MAGICS[square].attacks[occupancy];
}

inline U64 get_bishop_attacks(int square, U64 occupancy) {
    occupancy &= BISHOP_MAGICS[square].mask;
    occupancy *= BISHOP_MAGICS[square].magic;
    occupancy >>= BISHOP_MAGICS[square].shift;
    return BISHOP_MAGICS[square].attacks[occupancy];
}

inline U64 get_queen_attacks(int square, U64 occupancy) {
    return get_rook_attacks(square, occupancy) | 
           get_bishop_attacks(square, occupancy);
}
