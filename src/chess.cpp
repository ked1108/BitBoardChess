#include <chrono>
#include <iostream>

#include "chess.h"
#include "movegen.h"
#include "zobrist.h"

void Board::init_start_position() {
    for (int i = 0; i < 6; i++) {
        pieces[i][P_WHITE] = 0ULL;
        pieces[i][P_BLACK] = 0ULL;
    }
    
    pieces[PAWN][P_WHITE]   = 0x000000000000FF00ULL;
    pieces[KNIGHT][P_WHITE] = 0x0000000000000042ULL;
    pieces[BISHOP][P_WHITE] = 0x0000000000000024ULL;
    pieces[ROOK][P_WHITE]   = 0x0000000000000081ULL;
    pieces[QUEEN][P_WHITE]  = 0x0000000000000008ULL;
    pieces[KING][P_WHITE]   = 0x0000000000000010ULL;
    
    pieces[PAWN][P_BLACK]   = 0x00FF000000000000ULL;
    pieces[KNIGHT][P_BLACK] = 0x4200000000000000ULL;
    pieces[BISHOP][P_BLACK] = 0x2400000000000000ULL;
    pieces[ROOK][P_BLACK]   = 0x8100000000000000ULL;
    pieces[QUEEN][P_BLACK]  = 0x0800000000000000ULL;
    pieces[KING][P_BLACK]   = 0x1000000000000000ULL;
    
    occupancies[P_WHITE] = 0ULL;
    for (int i = 0; i < 6; i++) {
        occupancies[P_WHITE] |= pieces[i][P_WHITE];
    }
    
    occupancies[P_BLACK] = 0ULL;
    for (int i = 0; i < 6; i++) {
        occupancies[P_BLACK] |= pieces[i][P_BLACK];
    }
    
    occupancies[P_BOTH] = occupancies[P_WHITE] | occupancies[P_BLACK];
    
    side = P_WHITE;
    enpassant = -1;
    castle = WK | WQ | BK | BQ;

    hash = compute_hash(*this);
}

void Board::update_hash() {
    hash = compute_hash(*this);
}


void Board::print_board() {
    const char piece_chars[6] = {'P', 'N', 'B', 'R', 'Q', 'K'};
    
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << " ";
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            char c = '.';
            
            for (int piece = 0; piece < 6; piece++) {
                if (get_bit(pieces[piece][P_WHITE], square)) {
                    c = piece_chars[piece];
                } else if (get_bit(pieces[piece][P_BLACK], square)) {
                    c = piece_chars[piece] + 32;
                }
            }
            std::cout << c << " ";
        }
        std::cout << "\n";
    }
    std::cout << "  a b c d e f g h\n";
    std::cout << "Side: " << (side == P_WHITE ? "White" : "Black") << "\n";
}

bool Board::is_square_attacked(int square, int by_side) {
    if (PAWN_ATTACKS[!by_side][square] & pieces[PAWN][by_side])
        return true;
    if (KNIGHT_ATTACKS[square] & pieces[KNIGHT][by_side])
        return true;
    if (KING_ATTACKS[square] & pieces[KING][by_side])
        return true;
    if (get_bishop_attacks(square, occupancies[P_BOTH]) & 
        (pieces[BISHOP][by_side] | pieces[QUEEN][by_side]))
        return true;
    if (get_rook_attacks(square, occupancies[P_BOTH]) & 
        (pieces[ROOK][by_side] | pieces[QUEEN][by_side]))
        return true;
    return false;
}

bool Board::in_check() {
    int king_square = get_LSB(pieces[KING][side]);
    return is_square_attacked(king_square, !side);
}

void Board::make_move(Move move) {
    int from = get_move_from(move);
    int to = get_move_to(move);
    int flags = get_move_flags(move);
    
    // Find piece type
    int piece_type = -1;
    for (int p = 0; p < 6; p++) {
        if (get_bit(pieces[p][side], from)) {
            piece_type = p;
            break;
        }
    }
    
    if (piece_type == -1) return;
    
    // Handle captures (except en passant)
    if (is_capture(move) && flags != 5) {
        for (int p = 0; p < 6; p++) {
            if (get_bit(pieces[p][!side], to)) {
                clear_bit(pieces[p][!side], to);
                break;
            }
        }
    }
    
    // Handle en passant capture
    if (flags == 5) {
        int captured_square = side == P_WHITE ? (to - 8) : (to + 8);
        clear_bit(pieces[PAWN][!side], captured_square);
    }
    
    // Move the piece
    clear_bit(pieces[piece_type][side], from);
    set_bit(pieces[piece_type][side], to);
    
    // Handle promotions
    if (is_promotion(move)) {
        clear_bit(pieces[PAWN][side], to);
        int promo_piece = ((flags & 3) == 3) ? QUEEN :
                         ((flags & 3) == 2) ? ROOK :
                         ((flags & 3) == 1) ? BISHOP : KNIGHT;
        set_bit(pieces[promo_piece][side], to);
    }
    
    // Handle castling - MOVE THE ROOK
    if (flags == 2) { // Kingside castle
        if (side == P_WHITE) {
            clear_bit(pieces[ROOK][P_WHITE], h1);
            set_bit(pieces[ROOK][P_WHITE], f1);
        } else {
            clear_bit(pieces[ROOK][P_BLACK], h8);
            set_bit(pieces[ROOK][P_BLACK], f8);
        }
    } else if (flags == 3) { // Queenside castle
        if (side == P_WHITE) {
            clear_bit(pieces[ROOK][P_WHITE], a1);
            set_bit(pieces[ROOK][P_WHITE], d1);
        } else {
            clear_bit(pieces[ROOK][P_BLACK], a8);
            set_bit(pieces[ROOK][P_BLACK], d8);
        }
    }
    
    // Update castling rights
    if (piece_type == KING) {
        if (side == P_WHITE) {
            castle &= ~(WK | WQ);
        } else {
            castle &= ~(BK | BQ);
        }
    } else if (piece_type == ROOK) {
        if (from == a1) castle &= ~WQ;
        else if (from == h1) castle &= ~WK;
        else if (from == a8) castle &= ~BQ;
        else if (from == h8) castle &= ~BK;
    }
    
    // Rook captured - remove castling rights
    if (is_capture(move)) {
        if (to == a1) castle &= ~WQ;
        else if (to == h1) castle &= ~WK;
        else if (to == a8) castle &= ~BQ;
        else if (to == h8) castle &= ~BK;
    }
    
    // Handle en passant square
    enpassant = -1;
    if (flags == 1) { // Double pawn push
        enpassant = side == P_WHITE ? (from + 8) : (from - 8);
    }
    
    // Update occupancies
    occupancies[P_WHITE] = 0ULL;
    occupancies[P_BLACK] = 0ULL;
    for (int p = 0; p < 6; p++) {
        occupancies[P_WHITE] |= pieces[p][P_WHITE];
        occupancies[P_BLACK] |= pieces[p][P_BLACK];
    }
    occupancies[P_BOTH] = occupancies[P_WHITE] | occupancies[P_BLACK];
    
    // Switch sides
    side = !side;

    update_hash();

}

// Square to algebraic notation converter
const char* square_to_string(int square) {
    static const char* square_names[64] = {
        "a1", "b1", "c1", "d1", "e1", "f1", "g1", "h1",
        "a2", "b2", "c2", "d2", "e2", "f2", "g2", "h2",
        "a3", "b3", "c3", "d3", "e3", "f3", "g3", "h3",
        "a4", "b4", "c4", "d4", "e4", "f4", "g4", "h4",
        "a5", "b5", "c5", "d5", "e5", "f5", "g5", "h5",
        "a6", "b6", "c6", "d6", "e6", "f6", "g6", "h6",
        "a7", "b7", "c7", "d7", "e7", "f7", "g7", "h7",
        "a8", "b8", "c8", "d8", "e8", "f8", "g8", "h8"
    };
    
    if (square >= 0 && square < 64) {
        return square_names[square];
    }
    return "??";
}

std::string move_to_string(Move move) {
    int from = get_move_from(move);
    int to = get_move_to(move);
    int flags = get_move_flags(move);
    
    std::string result = std::string(square_to_string(from)) + "-" + 
                         std::string(square_to_string(to));
    
    // Add promotion suffix
    if (is_promotion(move)) {
        int promo_piece = ((flags & 3) == 3) ? QUEEN :
                         ((flags & 3) == 2) ? ROOK :
                         ((flags & 3) == 1) ? BISHOP : KNIGHT;
        const char* promo_chars[] = {"N", "B", "R", "Q"};
        result += "=";
        result += promo_chars[promo_piece];
    }
    
    return result;
}

bool is_repetition(const std::vector<U64>& history, U64 current_hash) {
    int count = 0;
    for (U64 h : history) {
        if (h == current_hash) {
            count++;
            if (count >= 3) {
                return true;
            }
        }
    }
    return false;
}


GameState get_game_state(Board& board, const std::vector<U64>& history) {
    if (is_repetition(history, board.hash)) {
        return DRAW_REPETITION;
    }

    MoveList moves;
    generate_legal_moves(board, moves);
    
    if (moves.count == 0) {
        if (board.in_check()) {
            // Checkmate
            return board.side == P_WHITE ? CHECKMATE_BLACK : CHECKMATE_WHITE;
        } else {
            // Stalemate
            return STALEMATE;
        }
    }
    
    return PLAYING;
}

U64 perft(Board& board, int depth) {
    if (depth == 0) return 1ULL;
    
    MoveList moves;
    generate_legal_moves(board, moves);
    
    U64 nodes = 0;
    
    for (int i = 0; i < moves.count; i++) {
        Board temp = board;
        temp.make_move(moves.moves[i]);
        nodes += perft(temp, depth - 1);
    }
    
    return nodes;
}

void run_perft_test() {
    Board board;
    board.init_start_position();
    
    std::cout << "\n=== PERFT TEST ===" << std::endl;
    
    for (int depth = 1; depth <= 5; depth++) {
        auto start = std::chrono::high_resolution_clock::now();
        U64 nodes = perft(board, depth);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "Depth " << depth << ": " << nodes << " nodes in " 
                  << duration.count() << "ms" << std::endl;
    }
}
