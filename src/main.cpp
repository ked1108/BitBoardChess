#include "raylib.h"
#include "chess.h"
#include "movegen.h"
#include "ai.h"
#include "zobrist.h"
#include <iostream>

const int SCREEN_WIDTH = 1000;
const int SCREEN_HEIGHT = 1000;
const int CELL_SIZE = 100;
const int BOARD_OFFSET = 100; // Offset from edge

// Game state
bool dragging = false;
int drag_from_square = -1;
Move drag_move = 0;
MoveList legal_moves;
Texture2D pieces_texture;

// Get rectangle from spritesheet for a piece
Rectangle get_piece_rect(int piece_type, int color) {
    int piece_size = pieces_texture.width / 6;
    
    // Spritesheet layout: King, Queen, Bishop, Knight, Rook, Pawn (row 0=white, row 1=black)
    int index = 0;
    switch (piece_type) {
        case KING:   index = 0; break;
        case QUEEN:  index = 1; break;
        case BISHOP: index = 2; break;
        case KNIGHT: index = 3; break;
        case ROOK:   index = 4; break;
        case PAWN:   index = 5; break;
    }
    
    int row = (color == P_BLACK) ? 1 : 0;
    
    return (Rectangle){ 
        index * piece_size, 
        row * piece_size, 
        piece_size, 
        piece_size 
    };
}

int screen_to_square(Vector2 pos) {
    if (pos.x < BOARD_OFFSET || pos.x >= BOARD_OFFSET + 8 * CELL_SIZE ||
        pos.y < BOARD_OFFSET || pos.y >= BOARD_OFFSET + 8 * CELL_SIZE) {
        return -1;
    }
    
    int file = (int)((pos.x - BOARD_OFFSET) / CELL_SIZE);
    int rank = 7 - (int)((pos.y - BOARD_OFFSET) / CELL_SIZE); // Flip rank
    
    return rank * 8 + file;
}

Vector2 square_to_screen(int square) {
    int file = square % 8;
    int rank = square / 8;
    
    return (Vector2){
        BOARD_OFFSET + file * CELL_SIZE,
        BOARD_OFFSET + (7 - rank) * CELL_SIZE
    };
}

void draw_board(Board& board) {
    // Draw squares
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Color square_color = ((rank + file) % 2 == 0) ? LIGHTGRAY : DARKGRAY;
            DrawRectangle(
                BOARD_OFFSET + file * CELL_SIZE, 
                BOARD_OFFSET + rank * CELL_SIZE,
                CELL_SIZE, 
                CELL_SIZE, 
                square_color
            );
        }
    }
    
    // Highlight legal moves when dragging
    if (dragging) {
        for (int i = 0; i < legal_moves.count; i++) {
            int to_square = get_move_to(legal_moves.moves[i]);
            Vector2 pos = square_to_screen(to_square);
            
            Color highlight = is_capture(legal_moves.moves[i]) ? 
                (Color){255, 0, 0, 100} : (Color){0, 255, 0, 100};
            
            DrawRectangle(pos.x, pos.y, CELL_SIZE, CELL_SIZE, highlight);
        }
    }
    
    // Draw pieces
    for (int piece = 0; piece < 6; piece++) {
        for (int color = 0; color < 2; color++) {
            U64 bb = board.pieces[piece][color];
            
            while (bb) {
                int square = pop_LSB(bb);
                
                // Skip the dragged piece
                if (dragging && square == drag_from_square) {
                    continue;
                }
                
                Vector2 pos = square_to_screen(square);
                Rectangle src_rect = get_piece_rect(piece, color);
                Rectangle dst_rect = { pos.x, pos.y, CELL_SIZE, CELL_SIZE };
                
                DrawTexturePro(pieces_texture, src_rect, dst_rect, 
                              (Vector2){0, 0}, 0.0f, WHITE);
            }
        }
    }
}

// Draw promotion dialog overlay (returns selected piece type or -1 if not selected yet)
int draw_promotion_dialog(Vector2 mouse_pos, int color, Texture2D& pieces_texture) {
    const int DIALOG_WIDTH = 400;
    const int DIALOG_HEIGHT = 120;
    const int PIECE_SIZE = 90;
    
    int center_x = SCREEN_WIDTH / 2 - DIALOG_WIDTH / 2;
    int center_y = SCREEN_HEIGHT / 2 - DIALOG_HEIGHT / 2;
    
    // Define piece order: Queen, Rook, Bishop, Knight
    int piece_types[4] = {QUEEN, ROOK, BISHOP, KNIGHT};
    const char* piece_names[4] = {"Queen", "Rook", "Bishop", "Knight"};
    
    // Draw semi-transparent overlay
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.7f));
    
    // Draw dialog background
    DrawRectangle(center_x, center_y, DIALOG_WIDTH, DIALOG_HEIGHT, (Color){240, 240, 240, 255});
    DrawRectangleLinesEx(
        (Rectangle){(float)center_x, (float)center_y, (float)DIALOG_WIDTH, (float)DIALOG_HEIGHT}, 
        3, 
        BLACK
    );
    
    DrawText("Choose promotion piece:", center_x + 10, center_y + 5, 20, BLACK);
    
    // Draw the four promotion options
    int selected_piece = -1;
    
    for (int i = 0; i < 4; i++) {
        Rectangle button = {
            (float)(center_x + 10 + i * 95),
            (float)(center_y + 30),
            (float)PIECE_SIZE,
            (float)PIECE_SIZE
        };
        
        bool hovered = CheckCollisionPointRec(mouse_pos, button);
        
        // Draw button background
        Color button_color = hovered ? Fade(YELLOW, 0.3f) : Fade(WHITE, 0.5f);
        DrawRectangleRec(button, button_color);
        DrawRectangleLinesEx(button, 2, DARKGRAY);
        
        // Draw piece sprite
        Rectangle src_rect = get_piece_rect(piece_types[i], color);
        Rectangle dst_rect = {
            button.x + 5,
            button.y + 5,
            80,
            80
        };
        
        DrawTexturePro(pieces_texture, src_rect, dst_rect, 
                      (Vector2){0, 0}, 0.0f, WHITE);
        
        // Check for click
        if (hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            selected_piece = piece_types[i];
        }
    }
    
    return selected_piece;
}

void draw_evaluation_bar(int evaluation) {
    const int BAR_WIDTH = 40;
    const int BAR_HEIGHT = SCREEN_HEIGHT - 200;
    const int BAR_X = SCREEN_WIDTH - 100;
    const int BAR_Y = 100;
    
    // Clamp evaluation to reasonable range
    int clamped_eval = std::max(-2000, std::min(2000, evaluation));
    
    // Calculate bar position (0 = even, positive = white advantage)
    float ratio = (float)clamped_eval / 2000.0f;
    int white_height = (int)(BAR_HEIGHT * (0.5f + ratio * 0.5f));
    int black_height = BAR_HEIGHT - white_height;
    
    // Draw background
    DrawRectangle(BAR_X, BAR_Y, BAR_WIDTH, BAR_HEIGHT, DARKGRAY);
    
    // Draw black advantage (top)
    DrawRectangle(BAR_X, BAR_Y, BAR_WIDTH, black_height, (Color){50, 50, 50, 255});
    
    // Draw white advantage (bottom)
    DrawRectangle(BAR_X, BAR_Y + black_height, BAR_WIDTH, white_height, (Color){240, 240, 240, 255});
    
    // Draw border
    DrawRectangleLines(BAR_X, BAR_Y, BAR_WIDTH, BAR_HEIGHT, BLACK);
    
    // Draw evaluation number
    char eval_text[32];
    if (evaluation > 0) {
        sprintf(eval_text, "+%.1f", evaluation / 100.0f);
    } else {
        sprintf(eval_text, "%.1f", evaluation / 100.0f);
    }
    
    DrawText(eval_text, BAR_X - 10, BAR_Y + BAR_HEIGHT + 10, 20, BLACK);
    DrawText("White", BAR_X - 10, BAR_Y + BAR_HEIGHT + 35, 16, DARKGRAY);
    DrawText("Black", BAR_X - 10, BAR_Y - 30, 16, DARKGRAY);
}


int main() {
    std::cout << "Initializing chess engine...\n";
    
    init_leaper_attacks();
    init_sliders_attacks();
    init_zobrist();
    
    Board board;
    board.init_start_position();

    bool play_against_ai = true;
    int ai_color = P_BLACK;  
    
    GameState game_state = PLAYING;
    bool showing_promotion = false;
    int promotion_to_square = -1;
    Move pending_promotion_move = 0;

    std::vector<U64> game_position_history;
    game_position_history.push_back(board.hash);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Bitboard Chess Engine");
    SetTargetFPS(60);
    
    pieces_texture = LoadTexture("pieces.png");
    
    Move pending_move = 0;
    
    while (!WindowShouldClose()) {
        Vector2 mouse_pos = GetMousePosition();
        
        if (showing_promotion) {
            int selected_piece = draw_promotion_dialog(mouse_pos, board.side == P_WHITE ? P_BLACK : P_WHITE, pieces_texture);
            
            if (selected_piece != -1) {
                // User selected a promotion piece
                // Find the matching promotion move
                for (int i = 0; i < legal_moves.count; i++) {
                    Move m = legal_moves.moves[i];
                    
                    if (get_move_from(m) == drag_from_square && 
                        get_move_to(m) == promotion_to_square &&
                        is_promotion(m)) {
                        
                        int flags = get_move_flags(m);
                        int promo_piece = ((flags & 3) == 3) ? QUEEN :
                                        ((flags & 3) == 2) ? ROOK :
                                        ((flags & 3) == 1) ? BISHOP : KNIGHT;
                        
                        if (promo_piece == selected_piece) {
                            // Make the move
                            board.make_move(m);
                            game_position_history.push_back(board.hash);
                            
                            // Check game state
                            game_state = get_game_state(board, game_position_history);                            
                            break;
                        }
                    }
                }
                
                // Close promotion dialog
                showing_promotion = false;
                dragging = false;
                drag_from_square = -1;
                legal_moves.clear();
            }
            
            // Don't process other input while showing promotion dialog
            BeginDrawing();
            ClearBackground(BLACK);
            draw_board(board);
            
            // Draw promotion dialog overlay
            draw_promotion_dialog(mouse_pos, board.side == P_WHITE ? P_BLACK : P_WHITE, pieces_texture);
            
            EndDrawing();
            continue; // Skip rest of the loop
        }
        
        // Only allow moves if game is still playing and not showing promotion
        if (game_state == PLAYING) {
            // Mouse pressed - start dragging
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                int square = screen_to_square(mouse_pos);
                
                if (square >= 0 && square < 64) {
                    U64 our_pieces = board.occupancies[board.side];
                    
                    if (get_bit(our_pieces, square)) {
                        dragging = true;
                        drag_from_square = square;
                        
                        MoveList all_moves;
                        generate_legal_moves(board, all_moves);
                        
                        legal_moves.clear();
                        for (int i = 0; i < all_moves.count; i++) {
                            if (get_move_from(all_moves.moves[i]) == square) {
                                legal_moves.add(all_moves.moves[i]);
                            }
                        }
                    }
                }
            }
            
            // Mouse released - try to make move
            if (dragging && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                int to_square = screen_to_square(mouse_pos);
                
                if (to_square >= 0) {
                    Move selected_move = 0;
                    bool is_promo = false;
                    
                    // Check if this is a legal move
                    for (int i = 0; i < legal_moves.count; i++) {
                        if (get_move_to(legal_moves.moves[i]) == to_square) {
                            selected_move = legal_moves.moves[i];
                            if (is_promotion(selected_move)) {
                                is_promo = true;
                            }
                            break;
                        }
                    }
                    
                    if (selected_move != 0) {
                        if (is_promo) {
                            // Show promotion dialog instead of making move immediately
                            showing_promotion = true;
                            promotion_to_square = to_square;
                            // Don't clear dragging state yet - needed for move completion
                        } else {
                            // Non-promotion move - execute immediately
                            board.make_move(selected_move);
                            game_position_history.push_back(board.hash);
                            
                            std::cout << "\nMove made: " << drag_from_square 
                                    << " -> " << to_square << "\n";
                            board.print_board();
                            
                            game_state = get_game_state(board, game_position_history);
                            if (game_state != PLAYING) {
                                if (game_state == CHECKMATE_WHITE)
                                    std::cout << "Checkmate! White wins!\n";
                                else if (game_state == CHECKMATE_BLACK)
                                    std::cout << "Checkmate! Black wins!\n";
                                else
                                    std::cout << "Stalemate! Draw!\n";
                            }
                            
                            dragging = false;
                            drag_from_square = -1;
                            legal_moves.clear();
                        }
                    } else {
                        dragging = false;
                        drag_from_square = -1;
                        legal_moves.clear();
                    }
                } else {
                    dragging = false;
                    drag_from_square = -1;
                    legal_moves.clear();
                }
            }
        }
        if (play_against_ai && board.side == ai_color && game_state == PLAYING && !showing_promotion) {            
            Move ai_move = get_best_move(board, MAX_DEPTH);
            
            if (ai_move != 0) {
                board.make_move(ai_move);
                game_position_history.push_back(board.hash);
                game_state = get_game_state(board, game_position_history);
            }
        }
        
        // Reset game with 'R' key
        if (IsKeyPressed(KEY_R)) {
            board.init_start_position();
            game_state = PLAYING;
            showing_promotion = false;
            dragging = false;
            game_position_history.clear();
            game_position_history.push_back(board.hash);
            std::cout << "\nGame reset!\n";
        }
        
        // Draw everything
        BeginDrawing();
        ClearBackground(BLACK);
        
        draw_board(board);

        // Draw dragged piece
        if (dragging && IsMouseButtonDown(MOUSE_LEFT_BUTTON) && !showing_promotion) {
            int piece_type = -1;
            int piece_color = board.side;
            
            for (int p = 0; p < 6; p++) {
                U64 bb = board.pieces[p][piece_color];
                if (get_bit(bb, drag_from_square)) {
                    piece_type = p;
                    break;
                }
            }
            
            if (piece_type >= 0) {
                Rectangle src_rect = get_piece_rect(piece_type, piece_color);
                Rectangle dst_rect = { 
                    mouse_pos.x - CELL_SIZE * 0.5f, 
                    mouse_pos.y - CELL_SIZE * 0.5f, 
                    CELL_SIZE, 
                    CELL_SIZE 
                };
                DrawTexturePro(pieces_texture, src_rect, dst_rect, 
                            (Vector2){0, 0}, 0.0f, WHITE);
            }
        }

        int current_eval = get_current_evaluation(board);
        draw_evaluation_bar(current_eval);
        
        // Draw game over overlay
        if (game_state != PLAYING) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
            
            const char* message = "";
            if (game_state == CHECKMATE_WHITE) message = "CHECKMATE - WHITE WINS!";
            else if (game_state == CHECKMATE_BLACK) message = "CHECKMATE - BLACK WINS!";
            else if (game_state == STALEMATE) message = "STALEMATE - DRAW!";
            else message = "DRAW BY REPETITION!";

            int text_width = MeasureText(message, 40);
            DrawText(message, SCREEN_WIDTH/2 - text_width/2, SCREEN_HEIGHT/2 - 40, 40, WHITE);
            DrawText("Press R to restart", SCREEN_WIDTH/2 - 90, SCREEN_HEIGHT/2 + 10, 20, LIGHTGRAY);
        }
        
        EndDrawing();
    }

    
    UnloadTexture(pieces_texture);
    CloseWindow();
    
    return 0;
}
