#include "ai.h"
#include "movegen.h"
#include <algorithm>
#include <iostream>
#include <climits>

// Piece values
const int PIECE_VALUES[6] = {
    100,   // Pawn
    320,   // Knight
    330,   // Bishop
    500,   // Rook
    900,   // Queen
    20000  // King
};

// Piece-square tables (from white's perspective)
// Pawns
const int PAWN_TABLE[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
     5,  5, 10, 25, 25, 10,  5,  5,
     0,  0,  0, 20, 20,  0,  0,  0,
     5, -5,-10,  0,  0,-10, -5,  5,
     5, 10, 10,-20,-20, 10, 10,  5,
     0,  0,  0,  0,  0,  0,  0,  0
};

// Knights
const int KNIGHT_TABLE[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50
};

// Bishops
const int BISHOP_TABLE[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20
};

// Rooks
const int ROOK_TABLE[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
     5, 10, 10, 10, 10, 10, 10,  5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
     0,  0,  0,  5,  5,  0,  0,  0
};

// Queens
const int QUEEN_TABLE[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
     -5,  0,  5,  5,  5,  5,  0, -5,
      0,  0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};

// Kings (middlegame)
const int KING_TABLE[64] = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
     20, 20,  0,  0,  0,  0, 20, 20,
     20, 30, 10,  0,  0, 10, 30, 20
};

const int* PIECE_SQUARE_TABLES[6] = {
    PAWN_TABLE, KNIGHT_TABLE, BISHOP_TABLE,
    ROOK_TABLE, QUEEN_TABLE, KING_TABLE
};

// Flip square for black's perspective
int flip_square(int square) {
    return square ^ 56; // XOR with 56 flips rank
}

// Evaluate position from current side's perspective
int evaluate_position(Board& board) {
    int score = 0;
    
    // Material and positional evaluation
    for (int piece = 0; piece < 6; piece++) {
        // White pieces
        U64 white_pieces = board.pieces[piece][P_WHITE];
        while (white_pieces) {
            int square = pop_LSB(white_pieces);
            score += PIECE_VALUES[piece];
            score += PIECE_SQUARE_TABLES[piece][square];
        }
        
        // Black pieces
        U64 black_pieces = board.pieces[piece][P_BLACK];
        while (black_pieces) {
            int square = pop_LSB(black_pieces);
            score -= PIECE_VALUES[piece];
            score -= PIECE_SQUARE_TABLES[piece][flip_square(square)];
        }
    }
    
    // Return from current side's perspective
    return board.side == P_WHITE ? score : -score;
}
// Move scoring for ordering
int score_move(Board& board, Move move) {
    int score = 0;
    int from = get_move_from(move);
    int to = get_move_to(move);
    
    // MVV-LVA (Most Valuable Victim - Least Valuable Attacker)
    if (is_capture(move)) {
        int attacker_value = 0;
        int victim_value = 0;
        
        // Find attacker
        for (int p = 0; p < 6; p++) {
            if (get_bit(board.pieces[p][board.side], from)) {
                attacker_value = PIECE_VALUES[p];
                break;
            }
        }
        
        // Find victim
        for (int p = 0; p < 6; p++) {
            if (get_bit(board.pieces[p][!board.side], to)) {
                victim_value = PIECE_VALUES[p];
                break;
            }
        }
        
        score = 10 * victim_value - attacker_value;
    }
    
    // Bonus for promotions
    if (is_promotion(move)) {
        score += 800;
    }
    
    // Penalty for moving into attacked squares
    if (board.is_square_attacked(to, !board.side)) {
        score -= 50;
    }
    
    return score;
}

// Sort moves by score (best first)
void order_moves(Board& board, MoveList& moves) {
    std::pair<int, Move> scored_moves[256];
    
    for (int i = 0; i < moves.count; i++) {
        scored_moves[i] = {score_move(board, moves.moves[i]), moves.moves[i]};
    }
    
    // Simple bubble sort (good enough for small move lists)
    std::sort(scored_moves, scored_moves + moves.count, 
        [](const std::pair<int, Move>& a, const std::pair<int, Move>& b) {
            return a.first > b.first;  // Descending order
        });
    
    // Copy sorted moves back to the list
    for (int i = 0; i < moves.count; i++) {
        moves.moves[i] = scored_moves[i].second;
    }
}

int negamax(Board& board, int depth, int alpha, int beta) {
    if (depth == 0) {
        return evaluate_position(board);
    }
    
    MoveList moves;
    generate_legal_moves(board, moves);
    
    if (moves.count == 0) {
        if (board.in_check()) {
            return -CHECKMATE_SCORE - depth;
        }
        return 0;
    }
    
    // Move ordering for better pruning
    order_moves(board, moves);
    
    int max_score = -INFINITY_SCORE;
    
    for (int i = 0; i < moves.count; i++) {
        Board temp = board;
        temp.make_move(moves.moves[i]);
        
        int score = -negamax(temp, depth - 1, -beta, -alpha);
        
        max_score = std::max(max_score, score);
        alpha = std::max(alpha, score);
        
        if (alpha >= beta) {
            break;
        }
    }
    
    return max_score;
}

Move get_best_move(Board& board, int depth) {
    MoveList moves;
    generate_legal_moves(board, moves);
    
    if (moves.count == 0) return 0;
    
    // Order moves before searching
    order_moves(board, moves);
    
    Move best_move = moves.moves[0];
    int best_score = -INFINITY_SCORE;
    int alpha = -INFINITY_SCORE;
    int beta = INFINITY_SCORE;
    
    std::cout << "\n=== AI THINKING (depth " << depth << ") ===" << std::endl;
    
    for (int i = 0; i < moves.count; i++) {
        Board temp = board;
        temp.make_move(moves.moves[i]);
        
        int score = -negamax(temp, depth - 1, -beta, -alpha);
        
        if (score > best_score) {
            best_score = score;
            best_move = moves.moves[i];
        }
        
        alpha = std::max(alpha, score);
    }
    
    std::cout << "Best move: " << move_to_string(best_move) << std::endl;
    
    return best_move;
}

// Function to get current evaluation for display
int get_current_evaluation(Board& board) {
    return evaluate_position(board);
}