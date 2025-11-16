#include "movegen.h"
#include <cstring>
#include <random>

U64 KNIGHT_ATTACKS[64];
U64 KING_ATTACKS[64];
U64 PAWN_ATTACKS[2][64];

MagicEntry ROOK_MAGICS[64];
MagicEntry BISHOP_MAGICS[64];

// Storage for attack tables
U64 ROOK_ATTACK_TABLE[64 * 4096];
U64 BISHOP_ATTACK_TABLE[64 * 512];

// Relevant bit counts for each square
const int ROOK_RELEVANT_BITS[64] = {
    12, 11, 11, 11, 11, 11, 11, 12,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    11, 10, 10, 10, 10, 10, 10, 11,
    12, 11, 11, 11, 11, 11, 11, 12
};

const int BISHOP_RELEVANT_BITS[64] = {
    6, 5, 5, 5, 5, 5, 5, 6,
    5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 7, 7, 7, 7, 5, 5,
    5, 5, 7, 9, 9, 7, 5, 5,
    5, 5, 7, 9, 9, 7, 5, 5,
    5, 5, 7, 7, 7, 7, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5,
    6, 5, 5, 5, 5, 5, 5, 6
};

// ============================================================================
// LEAPING PIECE ATTACK GENERATION
// ============================================================================


U64 generate_knight_attacks(int square) {
    U64 attacks = 0ULL;
    U64 knights = 0ULL;
    set_bit(knights, square);
    
    // North-North-East: shift up 2 ranks, right 1 file (eliminate h-file)
    attacks |= (knights << 17) & ~FILE_A;
    
    // North-North-West: shift up 2 ranks, left 1 file (eliminate a-file)
    attacks |= (knights << 15) & ~FILE_H;
    
    // North-East-East: shift up 1 rank, right 2 files (eliminate g+h files)
    attacks |= (knights << 10) & ~FILE_AB;
    
    // North-West-West: shift up 1 rank, left 2 files (eliminate a+b files)
    attacks |= (knights << 6) & ~FILE_GH;
    
    // South-South-East: shift down 2 ranks, right 1 file (eliminate h-file)
    attacks |= (knights >> 15) & ~FILE_A;
    
    // South-South-West: shift down 2 ranks, left 1 file (eliminate a-file)
    attacks |= (knights >> 17) & ~FILE_H;
    
    // South-East-East: shift down 1 rank, right 2 files (eliminate g+h files)
    attacks |= (knights >> 6) & ~FILE_AB;
    
    // South-West-West: shift down 1 rank, left 2 files (eliminate a+b files)
    attacks |= (knights >> 10) & ~FILE_GH;
    
    return attacks;
}


U64 generate_king_attacks(int square) {
    U64 attacks = 0ULL;
    U64 king = 0ULL;
    set_bit(king, square);
    
    attacks |= (king << 1) & ~FILE_A;
    attacks |= (king >> 1) & ~FILE_H;
    attacks |= king << 8;
    attacks |= king >> 8;
    attacks |= (king << 9) & ~FILE_A;
    attacks |= (king >> 9) & ~FILE_H;
    attacks |= (king << 7) & ~FILE_H;
    attacks |= (king >> 7) & ~FILE_A;
    
    return attacks;
}

U64 generate_pawn_attacks(int square, int color) {
    U64 attacks = 0ULL;
    U64 pawn = 0ULL;
    set_bit(pawn, square);
    
    if (color == 0) { // White
        attacks |= (pawn << 7) & ~FILE_H;
        attacks |= (pawn << 9) & ~FILE_A;
    } else { // Black
        attacks |= (pawn >> 7) & ~FILE_A;
        attacks |= (pawn >> 9) & ~FILE_H;
    }
    
    return attacks;
}

void init_leaper_attacks() {
    for (int square = 0; square < 64; square++) {
        KNIGHT_ATTACKS[square] = generate_knight_attacks(square);
        KING_ATTACKS[square] = generate_king_attacks(square);
        PAWN_ATTACKS[0][square] = generate_pawn_attacks(square, 0);
        PAWN_ATTACKS[1][square] = generate_pawn_attacks(square, 1);
    }
}

// ============================================================================
// SLIDING PIECE ATTACK GENERATION (ON-THE-FLY)
// ============================================================================

U64 generate_rook_attacks_otf(int square, U64 blockers) {
    U64 attacks = 0ULL;
    int rank = square / 8;
    int file = square % 8;
    
    // North
    for (int r = rank + 1; r <= 7; r++) {
        attacks |= (1ULL << (r * 8 + file));
        if (blockers & (1ULL << (r * 8 + file))) break;
    }
    
    // South
    for (int r = rank - 1; r >= 0; r--) {
        attacks |= (1ULL << (r * 8 + file));
        if (blockers & (1ULL << (r * 8 + file))) break;
    }
    
    // East
    for (int f = file + 1; f <= 7; f++) {
        attacks |= (1ULL << (rank * 8 + f));
        if (blockers & (1ULL << (rank * 8 + f))) break;
    }
    
    // West
    for (int f = file - 1; f >= 0; f--) {
        attacks |= (1ULL << (rank * 8 + f));
        if (blockers & (1ULL << (rank * 8 + f))) break;
    }
    
    return attacks;
}

U64 generate_bishop_attacks_otf(int square, U64 blockers) {
    U64 attacks = 0ULL;
    int rank = square / 8;
    int file = square % 8;
    
    // North-East
    for (int r = rank + 1, f = file + 1; r <= 7 && f <= 7; r++, f++) {
        attacks |= (1ULL << (r * 8 + f));
        if (blockers & (1ULL << (r * 8 + f))) break;
    }
    
    // North-West
    for (int r = rank + 1, f = file - 1; r <= 7 && f >= 0; r++, f--) {
        attacks |= (1ULL << (r * 8 + f));
        if (blockers & (1ULL << (r * 8 + f))) break;
    }
    
    // South-East
    for (int r = rank - 1, f = file + 1; r >= 0 && f <= 7; r--, f++) {
        attacks |= (1ULL << (r * 8 + f));
        if (blockers & (1ULL << (r * 8 + f))) break;
    }
    
    // South-West
    for (int r = rank - 1, f = file - 1; r >= 0 && f >= 0; r--, f--) {
        attacks |= (1ULL << (r * 8 + f));
        if (blockers & (1ULL << (r * 8 + f))) break;
    }
    
    return attacks;
}

// ============================================================================
// MAGIC BITBOARD MASKING
// ============================================================================

U64 mask_rook_attacks(int square) {
    U64 attacks = 0ULL;
    int rank = square / 8;
    int file = square % 8;
    
    // Mask all but edge squares (edges don't affect attacks)
    for (int r = rank + 1; r <= 6; r++) attacks |= (1ULL << (r * 8 + file));
    for (int r = rank - 1; r >= 1; r--) attacks |= (1ULL << (r * 8 + file));
    for (int f = file + 1; f <= 6; f++) attacks |= (1ULL << (rank * 8 + f));
    for (int f = file - 1; f >= 1; f--) attacks |= (1ULL << (rank * 8 + f));
    
    return attacks;
}

U64 mask_bishop_attacks(int square) {
    U64 attacks = 0ULL;
    int rank = square / 8;
    int file = square % 8;
    
    for (int r = rank + 1, f = file + 1; r <= 6 && f <= 6; r++, f++)
        attacks |= (1ULL << (r * 8 + f));
    for (int r = rank + 1, f = file - 1; r <= 6 && f >= 1; r++, f--)
        attacks |= (1ULL << (r * 8 + f));
    for (int r = rank - 1, f = file + 1; r >= 1 && f <= 6; r--, f++)
        attacks |= (1ULL << (r * 8 + f));
    for (int r = rank - 1, f = file - 1; r >= 1 && f >= 1; r--, f--)
        attacks |= (1ULL << (r * 8 + f));
    
    return attacks;
}

// ============================================================================
// MAGIC BITBOARD HELPERS
// ============================================================================

U64 set_occupancy(int index, int bits_in_mask, U64 attack_mask) {
    U64 occupancy = 0ULL;
    
    for (int count = 0; count < bits_in_mask; count++) {
        int square = get_LSB(attack_mask);
        attack_mask = attack_mask & (attack_mask - 1);
        
        if (index & (1 << count))
            occupancy |= (1ULL << square);
    }
    
    return occupancy;
}

U64 random_u64_fewbits() {
    static std::mt19937_64 gen(1070372);
    return gen() & gen() & gen();
}

U64 find_magic_number(int square, int relevant_bits, int is_bishop) {
    U64 occupancies[4096];
    U64 attacks[4096];
    U64 used[4096];
    
    U64 attack_mask = is_bishop ? mask_bishop_attacks(square) : 
                                   mask_rook_attacks(square);
    
    int occupancy_count = 1 << relevant_bits;
    
    // Generate all occupancies and their attacks
    for (int i = 0; i < occupancy_count; i++) {
        occupancies[i] = set_occupancy(i, relevant_bits, attack_mask);
        attacks[i] = is_bishop ? generate_bishop_attacks_otf(square, occupancies[i]) :
                                  generate_rook_attacks_otf(square, occupancies[i]);
    }
    
    // Test random magic numbers
    for (int random_count = 0; random_count < 100000000; random_count++) {
        U64 magic = random_u64_fewbits();
        
        if (__builtin_popcountll((attack_mask * magic) & 0xFF00000000000000ULL) < 6)
            continue;
        
        memset(used, 0, sizeof(used));
        
        int i, fail;
        for (i = 0, fail = 0; !fail && i < occupancy_count; i++) {
            int index = (int)((occupancies[i] * magic) >> (64 - relevant_bits));
            
            if (used[index] == 0ULL)
                used[index] = attacks[i];
            else if (used[index] != attacks[i])
                fail = 1;
        }
        
        if (!fail)
            return magic;
    }
    
    return 0ULL;
}

// ============================================================================
// MAGIC BITBOARD INITIALIZATION
// ============================================================================

void init_sliders_attacks() {
    int rook_table_size = 0;
    int bishop_table_size = 0;
    
    // Initialize rook magics
    for (int square = 0; square < 64; square++) {
        ROOK_MAGICS[square].mask = mask_rook_attacks(square);
        ROOK_MAGICS[square].shift = 64 - ROOK_RELEVANT_BITS[square];
        ROOK_MAGICS[square].attacks = &ROOK_ATTACK_TABLE[rook_table_size];
        
        int occupancy_count = 1 << ROOK_RELEVANT_BITS[square];
        
        // Find magic number
        ROOK_MAGICS[square].magic = find_magic_number(square, 
                                                        ROOK_RELEVANT_BITS[square], 0);
        
        // Populate attack table
        for (int i = 0; i < occupancy_count; i++) {
            U64 occupancy = set_occupancy(i, ROOK_RELEVANT_BITS[square], 
                                          ROOK_MAGICS[square].mask);
            int index = (occupancy * ROOK_MAGICS[square].magic) >> 
                        ROOK_MAGICS[square].shift;
            ROOK_MAGICS[square].attacks[index] = generate_rook_attacks_otf(square, 
                                                                            occupancy);
        }
        
        rook_table_size += occupancy_count;
    }
    
    // Initialize bishop magics
    for (int square = 0; square < 64; square++) {
        BISHOP_MAGICS[square].mask = mask_bishop_attacks(square);
        BISHOP_MAGICS[square].shift = 64 - BISHOP_RELEVANT_BITS[square];
        BISHOP_MAGICS[square].attacks = &BISHOP_ATTACK_TABLE[bishop_table_size];
        
        int occupancy_count = 1 << BISHOP_RELEVANT_BITS[square];
        
        BISHOP_MAGICS[square].magic = find_magic_number(square, 
                                                          BISHOP_RELEVANT_BITS[square], 1);
        
        for (int i = 0; i < occupancy_count; i++) {
            U64 occupancy = set_occupancy(i, BISHOP_RELEVANT_BITS[square], 
                                          BISHOP_MAGICS[square].mask);
            int index = (occupancy * BISHOP_MAGICS[square].magic) >> 
                        BISHOP_MAGICS[square].shift;
            BISHOP_MAGICS[square].attacks[index] = generate_bishop_attacks_otf(square, 
                                                                                 occupancy);
        }
        
        bishop_table_size += occupancy_count;
    }
}
