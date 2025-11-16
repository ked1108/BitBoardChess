#include "chess.h"
#include "movegen.h"

void generate_pawn_moves(Board& board, MoveList& list) {
    U64 pawns = board.pieces[PAWN][board.side];
    int us = board.side;
    int them = !us;
    
    while (pawns) {
        int from = pop_LSB(pawns);
        int to;
        
        // Single push
        to = us == P_WHITE ? from + 8 : from - 8;
        if (to >= 0 && to < 64 && !get_bit(board.occupancies[P_BOTH], to)) {
            // Promotion
            if ((us == P_WHITE && to >= 56) || (us == P_BLACK && to <= 7)) {
                list.add(encode_move(from, to, 11)); // Queen promo
                list.add(encode_move(from, to, 10)); // Rook promo
                list.add(encode_move(from, to, 9));  // Bishop promo
                list.add(encode_move(from, to, 8));  // Knight promo
            } else {
                list.add(encode_move(from, to, 0)); // Quiet move
                
                // Double push
                if ((us == P_WHITE && from >= 8 && from <= 15) ||
                    (us == P_BLACK && from >= 48 && from <= 55)) {
                    int double_to = us == P_WHITE ? from + 16 : from - 16;
                    if (!get_bit(board.occupancies[P_BOTH], double_to)) {
                        list.add(encode_move(from, double_to, 1));
                    }
                }
            }
        }
        
        // Captures
        U64 attacks = PAWN_ATTACKS[us][from] & board.occupancies[them];
        while (attacks) {
            to = pop_LSB(attacks);
            // Promotion capture
            if ((us == P_WHITE && to >= 56) || (us == P_BLACK && to <= 7)) {
                list.add(encode_move(from, to, 15)); // Queen promo capture
                list.add(encode_move(from, to, 14)); // Rook promo capture
                list.add(encode_move(from, to, 13)); // Bishop promo capture
                list.add(encode_move(from, to, 12)); // Knight promo capture
            } else {
                list.add(encode_move(from, to, 4)); // Normal capture
            }
        }
        
        // En passant
        if (board.enpassant != -1) {
            if (get_bit(PAWN_ATTACKS[us][from], board.enpassant)) {
                list.add(encode_move(from, board.enpassant, 5));
            }
        }
    }
}

void generate_piece_moves(Board& board, MoveList& list, int piece_type) {
    U64 pieces_bb = board.pieces[piece_type][board.side];
    int us = board.side;
    int them = !us;
    
    while (pieces_bb) {
        int from = pop_LSB(pieces_bb);
        U64 attacks = 0ULL;
        
        switch (piece_type) {
            case KNIGHT:
                attacks = KNIGHT_ATTACKS[from];
                break;
            case BISHOP:
                attacks = get_bishop_attacks(from, board.occupancies[P_BOTH]);
                break;
            case ROOK:
                attacks = get_rook_attacks(from, board.occupancies[P_BOTH]);
                break;
            case QUEEN:
                attacks = get_queen_attacks(from, board.occupancies[P_BOTH]);
                break;
            case KING:
                attacks = KING_ATTACKS[from];
                break;
        }
        
        // Remove friendly pieces
        attacks &= ~board.occupancies[us];
        
        while (attacks) {
            int to = pop_LSB(attacks);
            bool is_cap = get_bit(board.occupancies[them], to);
            list.add(encode_move(from, to, is_cap ? 4 : 0));
        }
    }
}

void generate_castling_moves(Board& board, MoveList& list) {
    if (board.in_check()) return; // Can't castle out of check
    
    if (board.side == P_WHITE) {
        // White kingside
        if (board.castle & WK) {
            if (!get_bit(board.occupancies[P_BOTH], f1) && 
                !get_bit(board.occupancies[P_BOTH], g1)) {
                if (!board.is_square_attacked(f1, P_BLACK)) {
                    list.add(encode_move(e1, g1, 2));
                }
            }
        }
        
        // White queenside
        if (board.castle & WQ) {
            if (!get_bit(board.occupancies[P_BOTH], d1) && 
                !get_bit(board.occupancies[P_BOTH], c1) &&
                !get_bit(board.occupancies[P_BOTH], b1)) {
                if (!board.is_square_attacked(d1, P_BLACK)) {
                    list.add(encode_move(e1, c1, 3));
                }
            }
        }
    } else {
        // Black kingside
        if (board.castle & BK) {
            if (!get_bit(board.occupancies[P_BOTH], f8) && 
                !get_bit(board.occupancies[P_BOTH], g8)) {
                if (!board.is_square_attacked(f8, P_WHITE)) {
                    list.add(encode_move(e8, g8, 2));
                }
            }
        }
        
        // Black queenside
        if (board.castle & BQ) {
            if (!get_bit(board.occupancies[P_BOTH], d8) && 
                !get_bit(board.occupancies[P_BOTH], c8) &&
                !get_bit(board.occupancies[P_BOTH], b8)) {
                if (!board.is_square_attacked(d8, P_WHITE)) {
                    list.add(encode_move(e8, c8, 3));
                }
            }
        }
    }
}

void generate_moves(Board& board, MoveList& list) {
    list.clear();
    
    generate_pawn_moves(board, list);
    generate_piece_moves(board, list, KNIGHT);
    generate_piece_moves(board, list, BISHOP);
    generate_piece_moves(board, list, ROOK);
    generate_piece_moves(board, list, QUEEN);
    generate_piece_moves(board, list, KING);
    generate_castling_moves(board, list);
}


void generate_legal_moves(Board& board, MoveList& list) {
    MoveList pseudo_legal;
    generate_moves(board, pseudo_legal);
    
    list.clear();
    
    for (int i = 0; i < pseudo_legal.count; i++) {
        Board temp = board;
        temp.make_move(pseudo_legal.moves[i]);
        
        // Check if king is in check after move
        temp.side = !temp.side; // Switch back to check our king
        if (!temp.in_check()) {
            list.add(pseudo_legal.moves[i]);
        }
    }
}
