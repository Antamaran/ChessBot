#ifndef BOARD_H
#define BOARD_H

#include <vector>
#include <string>
#include <array>
#include <cstdint>
#include "piece.h"
#include <optional>
#include <iostream>


struct Square {
    int index;          
    std::string color;  
    int pieceIndex = -1;
};

struct Move {
    int square; 
    bool capture=false;
    bool isPromotion=false;
};
struct BotMove {
    int from;
    int to;
    bool capture=false;
    bool isPromotion;
};
struct Undo {
    int movedIndex = -1;
    int oldSquare = -1;
    int oldEnPassantSquare = -1;
    int capturedIndex = -1;

    bool wasCapture = false;
    Piece capturedPiece;

    bool wasCastling = false;
    int rookIndex = -1;
    int rookOldSquare = -1;

    bool isPromotion;
};

// Bitboard indices use 0..5 for Pawn..King.
enum BitboardPieceIndex : int {
    BB_PAWN = 0,
    BB_KNIGHT = 1,
    BB_BISHOP = 2,
    BB_ROOK = 3,
    BB_QUEEN = 4,
    BB_KING = 5,
    BB_PIECE_N = 6
};

constexpr int bbColorIndex(Color c) {
    return (c == Color::White) ? 0 : 1;
}

constexpr int bbPieceIndex(PieceType t) {
    switch (t) {
        case PieceType::Pawn: return BB_PAWN;
        case PieceType::Knight: return BB_KNIGHT;
        case PieceType::Bishop: return BB_BISHOP;
        case PieceType::Rook: return BB_ROOK;
        case PieceType::Queen: return BB_QUEEN;
        case PieceType::King: return BB_KING;
        default: return -1;
    }
}

struct BitboardState {
    // pieceBB[color][pieceType] -> occupancy mask for that piece set.
    std::array<std::array<uint64_t, BB_PIECE_N>, 2> pieceBB{}; //essentially pieceBB[color][pieceType]

    // Aggregate occupancy.
    uint64_t occWhite = 0ULL;
    uint64_t occBlack = 0ULL;
    uint64_t occAll = 0ULL;

    // Game state needed for move generation/search.
    int enPassantSquare = -1;
    uint8_t castlingRights = 0; // 1=WK, 2=WQ, 4=BK, 8=BQ
    bool whiteToMove = true;
};

class Board {
public:
    Board();

    int getSize() const;
    const Square& getSquare(int square) const;
    const std::vector<Piece>& getPieces() const;

    std::vector<Move> getLegalMoves(int square);
    std::vector<Move> getLegalCaptures(int square); //gets captures and promotions
    bool makeMove(int fromSquare, int toSquare);
    const Piece* getPieceAt(int square) const;
    bool isSquareAttacked(int square, Color byColor) const;
    Undo applyMoveNoCheck(int fromSquare, int toSquare);
    std::vector<Piece> pieces;
    int getCurrentEvaluation() const;
    const Piece* getKing(Color color) const;
    void undoMove(const Undo& u);
    Undo makeMoveWithUndo(int fromSquare, int toSquare);
    
    std::vector<Move> checkLegalMoves(int fromSquare, const std::vector<Move>& moves) ;
    
    std::vector<Square> squares;   // size 64
    int enPassantSquare = -1; 
    Piece removePieceAtIndex(int index);
    bool checkConsistency() const;
private:
    static const int SIZE = 8;
    std::vector<Move> getMoves(int square) const;
    int whiteKingSquare = 60;
    int blackKingSquare = 4;
    BitboardState bitboardState;

    int currentEval=0;
    void createBoard();

    void setupInitialPosition();

    // helpers
    bool isInsideBoard(int square) const;

    // piece-specific
    std::vector<Move> getBishopMoves(const Piece& piece) const;
    std::vector<Move> getPawnMoves(const Piece& pawn) const;
    std::vector<Move> getRookMoves(const Piece& piece) const;
    std::vector<Move> getKnightMoves(const Piece& piece) const;
    std::vector<Move> getQueenMoves(const Piece& piece) const;
    std::vector<Move> getKingMoves(const Piece& piece) const;
    
};

#endif
