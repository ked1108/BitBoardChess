#pragma once
#include "board.h"
#include <vector>
#include <string>

enum Piece {
    PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING
};

enum P_Color {
    P_WHITE, P_BLACK, P_BOTH
};

enum Square {
    a1, b1, c1, d1, e1, f1, g1, h1,
    a2, b2, c2, d2, e2, f2, g2, h2,
    a3, b3, c3, d3, e3, f3, g3, h3,
    a4, b4, c4, d4, e4, f4, g4, h4,
    a5, b5, c5, d5, e5, f5, g5, h5,
    a6, b6, c6, d6, e6, f6, g6, h6,
    a7, b7, c7, d7, e7, f7, g7, h7,
    a8, b8, c8, d8, e8, f8, g8, h8
};

// Castling rights bits
enum Castle {
    WK = 1, WQ = 2, BK = 4, BQ = 8
};

// Move encoding: 32-bit integer
// bits 0-5:   from square (0-63)
// bits 6-11:  to square (0-63)
// bits 12-15: flags
//   0000 = quiet move
//   0001 = double pawn push
//   0010 = king castle
//   0011 = queen castle
//   0100 = capture
//   0101 = ep capture
//   1000 = knight promotion
//   1001 = bishop promotion
//   1010 = rook promotion
//   1011 = queen promotion
//   1100 = knight promo capture
//   1101 = bishop promo capture
//   1110 = rook promo capture
//   1111 = queen promo capture

typedef int Move;

#define encode_move(from, to, flags) ((from) | ((to) << 6) | ((flags) << 12))
#define get_move_from(m) ((m) & 0x3F)
#define get_move_to(m) (((m) >> 6) & 0x3F)
#define get_move_flags(m) (((m) >> 12) & 0xF)

#define is_capture(m) (get_move_flags(m) & 4)
#define is_promotion(m) (get_move_flags(m) & 8)

struct Board {
    // 12 bitboards: 6 piece types × 2 colors
    U64 pieces[6][2];  // [piece_type][color]
    
    // Occupancy bitboards
    U64 occupancies[3]; // [WHITE, BLACK, BOTH]
    
    // Game state
    int side;           // Side to move
    int enpassant;      // En passant square (-1 if none)
    int castle;         // Castling rights (4 bits: KQkq)
    U64 hash;           // Zobrist hash of the position
    void init_start_position();
    void print_board();
    
    // Move operations
    void make_move(Move move);
    void unmake_move(Move move);
    
    // Attack detection
    bool is_square_attacked(int square, int by_side);
    bool in_check();
    void update_hash();
};

// Move list
struct MoveList {
    Move moves[256];
    int count;
    
    void add(Move move) {
        moves[count++] = move;
    }
    
    void clear() {
        count = 0;
    }
};

enum GameState {
    PLAYING,
    CHECKMATE_WHITE,
    CHECKMATE_BLACK,
    STALEMATE,
    DRAW_REPETITION
};

bool is_repetition(const std::vector<U64>& history, U64 current_hash);
const char* square_to_string(int square);
std::string move_to_string(Move move);

GameState get_game_state(Board& board, const std::vector<U64>& history);

U64 perft(Board& board, int depth);
void run_perft_test();


// Move generation
void generate_moves(Board& board, MoveList& list);
void generate_legal_moves(Board& board, MoveList& list);
