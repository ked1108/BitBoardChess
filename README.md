# BitBoardChess ♟️

A fully functional chess engine built from scratch in C++ using bitboard representation, featuring legal move generation, AI opponent with Negamax algorithm, and a graphical interface powered by Raylib.

![Chess Engine Demo](demo.gif)
*Interactive chess with real-time evaluation*

## Features

### Core Engine
- **Bitboard Representation**: 64-bit integers for lightning-fast board operations
- **Legal Move Generation**: Complete implementation of chess rules including:
  - Standard piece movements
  - Castling (kingside and queenside)
  - En passant captures
  - Pawn promotion with piece selection dialog
  - Check, checkmate, and stalemate detection
  - Threefold repetition draw detection

### AI Opponent
- **Negamax Algorithm** with alpha-beta pruning
- **Move Ordering** using MVV-LVA (Most Valuable Victim - Least Valuable Attacker)
- **Piece-Square Tables** for positional evaluation
- **Zobrist Hashing** for efficient position tracking
- Configurable search depth (default: 4 ply)

### User Interface
- **Drag-and-Drop** piece movement
- **Move Highlighting**: Shows legal moves and captures
- **Evaluation Bar**: Real-time display of position advantage
- **Promotion Dialog**: Interactive piece selection for pawn promotion
- **Clean, Minimalist Design** with piece sprites

### Advanced Features
- **Magic Bitboards** for sliding piece move generation (O(1) lookup)
- **Perft Testing** for move generation verification
- **Move Notation**: Algebraic notation (e.g., e2-e4, Nb1-c3)
- **Game State Management**: Complete state tracking with undo capability

## Technical Implementation

### Architecture

```
BitBoardChess/
├── src/
│   ├── main.cpp        # Game loop and UI rendering
│   ├── chess.cpp       # Board representation and game logic
│   ├── movegen.cpp     # Move generation and magic bitboards
│   ├── movelist.cpp    # Pseudo-legal and legal move filtering
│   ├── ai.cpp          # Negamax search and evaluation
│   └── zobrist.cpp     # Position hashing
│   ├── chess.h
│   ├── movegen.h
│   ├── ai.h
│   └── zobrist.h
└── assets/
    └── pieces.png      # Piece spritesheet
```

### Key Algorithms

**Bitboard Operations**: Represents the chess board as 12 bitboards (6 piece types × 2 colors), enabling bitwise operations for fast move generation.

**Magic Bitboards**: Pre-computed perfect hash functions for sliding piece (rook, bishop, queen) attack generation, achieving constant-time lookups.

**Negamax with Alpha-Beta**: Minimax variant that treats both players symmetrically by negating evaluations, with alpha-beta pruning for efficient search space reduction.

**Zobrist Hashing**: XOR-based position fingerprinting for O(1) repetition detection and potential transposition table integration.

## Getting Started

### Prerequisites

- C++17 or later
- CMake 3.10+
- Raylib library
- GCC/Clang compiler

### Installation

1. Clone the repository:
```
git clone https://github.com/ked1108/BitBoardChess.git
cd BitBoardChess
```

2. Install Raylib (if not already installed):
```
# On Ubuntu/Debian
sudo apt-get install libraylib-dev

# On macOS with Homebrew
brew install raylib

# Or build from source: https://github.com/raysan5/raylib
```

3. Build the project:
```
mkdir build
cd build
cmake ..
make
```

4. Run the engine:
```
./ChessEngine
```

## Usage

### Playing the Game

- **Move Pieces**: Click and drag pieces to move them
- **Legal Moves**: Highlighted in green (captures in red) when dragging
- **Promotion**: When a pawn reaches the back rank, a dialog appears to select the promotion piece
- **AI Mode**: Set `play_against_ai = true` in main.cpp (default is enabled)
- **Reset Game**: Press `R` to restart

### Configuration

Edit `ai.h` to adjust AI strength:

```
const int MAX_DEPTH = 4;  // Increase for stronger AI (slower)
```

Change AI color in `main.cpp`:

```
int ai_color = P_BLACK;  // P_WHITE or P_BLACK
```

## Performance

- **Move Generation**: ~50,000-100,000 positions/second at depth 4
- **Perft Verification**:
  ```
  perft(1) = 20
  perft(2) = 400
  perft(3) = 8,902
  perft(4) = 197,281
  perft(5) = 4,865,609 ✓
  ```

## Testing

Run perft tests to verify move generation correctness:

```
run_perft_test();
```

## Roadmap

- [ ] Transposition tables for caching evaluated positions
- [ ] Iterative deepening for better time management
- [ ] Quiescence search to avoid horizon effects
- [ ] Opening book integration
- [ ] Endgame tablebases
- [ ] UCI protocol support
- [ ] Online multiplayer
- [ ] Move history and notation display
- [ ] Save/load games (PGN format)

## Known Issues

- AI search can be slow at depth >5
- No time control implementation yet
- Limited opening knowledge

## Resources

- [Chess Programming Wiki](https://www.chessprogramming.org/)
- [Magic Bitboards Explained](https://www.chessprogramming.org/Magic_Bitboards)
- [Negamax Algorithm](https://www.chessprogramming.org/Negamax)
- [Zobrist Hashing](https://www.chessprogramming.org/Zobrist_Hashing)

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- Inspired by Sebastian Lague's youtube video
- Chess Programming Wiki community for extensive documentation
- Raylib for providing an excellent graphics library

## Author

**Kedar Shinde** - [GitHub](https://github.com/ked1108)

---

⭐ Star this repository if you found it helpful!