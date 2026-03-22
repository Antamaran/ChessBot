// piece.h
#pragma once

enum class PieceType {
    None,
    Pawn,
    Rook,
    Knight,
    Bishop,
    Queen,
    King
};

enum class Color {
    White,
    Black
};

struct Piece {
    PieceType type;
    Color color;
    int square;
    int movesMade;
    int value;
};


