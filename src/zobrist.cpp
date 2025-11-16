#include "zobrist.h"
#include "chess.h"
#include <random>

U64 ZOBRIST_PIECES[6][2][64];
U64 ZOBRIST_ENPASSANT[64];
U64 ZOBRIST_CASTLE[16];
U64 ZOBRIST_SIDE;

void init_zobrist() {
    std::mt19937_64 gen(314159265); // Fixed seed for reproducibility
    std::uniform_int_distribution<U64> dist;
    
    // Initialize piece hashes
    for (int piece = 0; piece < 6; piece++) {
        for (int color = 0; color < 2; color++) {
            for (int square = 0; square < 64; square++) {
                ZOBRIST_PIECES[piece][color][square] = dist(gen);
            }
        }
    }
    
    // Initialize en passant hashes
    for (int square = 0; square < 64; square++) {
        ZOBRIST_ENPASSANT[square] = dist(gen);
    }
    
    // Initialize castling hashes
    for (int i = 0; i < 16; i++) {
        ZOBRIST_CASTLE[i] = dist(gen);
    }
    
    // Initialize side to move hash
    ZOBRIST_SIDE = dist(gen);
}

U64 compute_hash(Board& board) {
    U64 hash = 0ULL;
    
    // Hash all pieces
    for (int piece = 0; piece < 6; piece++) {
        for (int color = 0; color < 2; color++) {
            U64 bb = board.pieces[piece][color];
            while (bb) {
                int square = pop_LSB(bb);
                hash ^= ZOBRIST_PIECES[piece][color][square];
            }
        }
    }
    
    // Hash en passant
    if (board.enpassant != -1) {
        hash ^= ZOBRIST_ENPASSANT[board.enpassant];
    }
    
    // Hash castling rights
    hash ^= ZOBRIST_CASTLE[board.castle];
    
    // Hash side to move
    if (board.side == P_BLACK) {
        hash ^= ZOBRIST_SIDE;
    }
    
    return hash;
}