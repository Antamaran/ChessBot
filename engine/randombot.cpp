#include <vector>
#include <cstdlib>
#include "board.h"
#include "piece.h"



BotMove getRandomMove(Board& board, Color botColor) {
    std::vector<BotMove> allMoves;

    for (const Piece& piece : board.getPieces()) {
        if (piece.color != botColor) continue;

        int sq = piece.square;

        auto moves = board.getLegalMoves(sq);
        for (const auto& m : moves) {
            allMoves.push_back({ sq, m.square });
        }
    }

    if (allMoves.empty()) {
        return { -1, -1 };
    }

    int randIndex = std::rand() % allMoves.size();
    return allMoves[randIndex];
}
