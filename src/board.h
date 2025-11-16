#pragma once

#include <cstdint>

typedef uint64_t U64;

#define set_bit(b, i) ((b) |= (1ULL << (i)))
#define get_bit(b, i) ((b) & (1ULL << (i)))
#define clear_bit(b, i) ((b) &= ~(1ULL << (i)))

#define get_LSB(b) (__builtin_ctzll(b))


inline int pop_LSB(U64 &b) {
    int i = get_LSB(b);
    b &= b - 1;
    return i;
}

const U64 FILE_A = 0x0101010101010101ULL;
const U64 FILE_B = 0x0202020202020202ULL;
const U64 FILE_G = 0x4040404040404040ULL;
const U64 FILE_H = 0x8080808080808080ULL;
const U64 FILE_AB = FILE_A | FILE_B;
const U64 FILE_GH = FILE_G | FILE_H;

const U64 RANK_1 = 0x00000000000000FFULL;
const U64 RANK_4 = 0x00000000FF000000ULL;
const U64 RANK_5 = 0x000000FF00000000ULL;
const U64 RANK_8 = 0xFF00000000000000ULL;

void print_bitboard(U64 bb);
