#include "board.h"
#include <string>
#include "randombot.cpp"
#include "BruteBot.cpp"

namespace {
constexpr int kBaseBruteDepth = 6;
constexpr int kOpeningDepthBoost = 2;
constexpr int kOpeningMovedPieceThreshold = 8;

// int getBruteSearchDepth(const Board& boardState) {
//     int movedPieces = 0;
//     for (const Piece& p : boardState.getPieces()) {
//         if (p.movesMade > 0) {
//             ++movedPieces;
//         }
//     }

//     if (movedPieces < kOpeningMovedPieceThreshold) {
//         return kBaseBruteDepth + kOpeningDepthBoost;
//     }

//     return kBaseBruteDepth;
// }
}

static Board board;
static std::vector<Move> cachedMoves;

extern "C" {

// board info
int getBoardSize() {
    return board.getSize();
}

// square color (row/col → square)
const char* getSquareColor(int row, int col) {
    static std::string color;
    if (row < 0 || row >= 8 || col < 0 || col >= 8) {
        color = "";
        return color.c_str();
    }
    int square = row * 8 + col;
    color = board.getSquare(square).color;
    return color.c_str();
}

// piece accessors
int getPieceCount() {
    return board.getPieces().size();
}

int getPieceType(int index) {
    if (index < 0 || index >= (int)board.getPieces().size()) return -1;
    return static_cast<int>(board.getPieces()[index].type);
}

int getPieceColor(int index) {
    if (index < 0 || index >= (int)board.getPieces().size()) return -1;
    return static_cast<int>(board.getPieces()[index].color);
}

int getPieceRow(int index) {
    if (index < 0 || index >= (int)board.getPieces().size()) return -1;
    return board.getPieces()[index].square / 8;
}

int getPieceCol(int index) {
    if (index < 0 || index >= (int)board.getPieces().size()) return -1;
    return board.getPieces()[index].square % 8;
}

void resetBoard() {
    board = Board();
}

bool makeMove(int fromSquare, int toSquare) {
    return board.makeMove(fromSquare, toSquare);
}

int getLegalMoveCount(int square) {
    if (square < 0 || square >= 64) {
        cachedMoves.clear();
        return 0;
    }
    cachedMoves = board.getLegalMoves(square);
    return cachedMoves.size();
}

int getLegalMoveSquare(int index) {
    if (index < 0 || index >= (int)cachedMoves.size()) return -1;
    return cachedMoves[index].square;
}
int makeRandomBotMove(int color) {
    auto botMove = getRandomMove(board, static_cast<Color>(color));

    if (botMove.from == -1)
        return 0; // no legal moves

    return board.makeMove(botMove.from, botMove.to);
}
int makeMiniMaxMove(int color) {
    auto botMove = findBestMove(board, 6, static_cast<Color>(color));

    if (botMove.from == -1)
        return 0; // no legal moves

    return board.makeMove(botMove.from, botMove.to);
}
void initializeHash(){
    initializeZobrist();
}

}
