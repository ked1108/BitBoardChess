#include <iostream>
#include "board.h"

void print_bitboard(U64 bb) {
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << " ";
        for (int file = 0; file < 8; file++) {
            int square = rank * 8 + file;
            std::cout << (get_bit(bb, square) ? "1 " : ". ");
        }
        std::cout << "\n";
    }
    std::cout << "  a b c d e f g h\n\n";
}