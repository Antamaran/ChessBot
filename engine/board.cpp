#include "board.h"
#include <algorithm>


Board::Board() {
    createBoard();
    setupInitialPosition();
}

void Board::createBoard() {
    squares.resize(64);

    for (int sq = 0; sq < 64; sq++) {
        int row = sq / 8;
        int col = sq % 8;

        squares[sq] = {sq, ((row + col) % 2 == 0) ? "white" : "black", -1};
    }
}
void Board::setupInitialPosition() {
    pieces.clear();
    for (Square& sq : squares) sq.pieceIndex = -1;
    currentEval = 0;
    whiteKingSquare = 60;
    blackKingSquare = 4;

    auto add = [&](Piece p) {
        currentEval += (p.color == Color::White) ? p.value : -p.value;
        pieces.push_back(p);
        squares[p.square].pieceIndex = pieces.size() - 1;
    };

    for (int col = 0; col < 8; col++) {
        
        add({PieceType::Pawn, Color::White, 6*8+col, 0, 1});
        add({PieceType::Pawn, Color::Black, 1*8+col, 0, 1});
    }

    add({PieceType::Rook, Color::White, 56, 0, 5});
    add({PieceType::Rook, Color::White, 63, 0, 5});
    add({PieceType::Rook, Color::Black, 0, 0, 5});
    add({PieceType::Rook, Color::Black, 7, 0, 5});

    add({PieceType::Knight, Color::White, 57, 0, 3});
    add({PieceType::Knight, Color::White, 62, 0, 3});
    add({PieceType::Knight, Color::Black, 1, 0, 3});
    add({PieceType::Knight, Color::Black, 6, 0, 3});

    add({PieceType::Bishop, Color::White, 58, 0, 3});
    add({PieceType::Bishop, Color::White, 61, 0, 3});
    add({PieceType::Bishop, Color::Black, 2, 0, 3});
    add({PieceType::Bishop, Color::Black, 5, 0, 3});

    add({PieceType::Queen, Color::White, 59, 0, 9});
    add({PieceType::Queen, Color::Black, 3, 0, 9});

    add({PieceType::King, Color::White, 60, 0, 0});
    add({PieceType::King, Color::Black, 4, 0, 0});
}

const std::vector<Piece>& Board::getPieces() const {
    return pieces;
}

const Square& Board::getSquare(int square) const {
    return squares[square];
}

int Board::getSize() const {
    return SIZE;
}
const Piece* Board::getPieceAt(int square) const {
    if (square < 0 || square >= 64) return nullptr;
    int idx = squares[square].pieceIndex;
    return idx >= 0 ? &pieces[idx] : nullptr;
}

std::vector<Move> Board::getMoves(int square) const {
    const Piece* piece = getPieceAt(square);
    if (!piece) return {};

    switch (piece->type) {
        case PieceType::Pawn:   return getPawnMoves(*piece);
        case PieceType::Rook:   return getRookMoves(*piece);
        case PieceType::Knight: return getKnightMoves(*piece);
        case PieceType::Bishop: return getBishopMoves(*piece);
        case PieceType::Queen:  return getQueenMoves(*piece);
        case PieceType::King:   return getKingMoves(*piece);
        default: return {};
    }
}



std::vector<Move> Board::getLegalMoves(int fromSquare) {
    if (fromSquare < 0 || fromSquare >= 64) return {};
    
    const Piece* piece = getPieceAt(fromSquare);
    if (!piece) return {};

    std::vector<Move> pseudoMoves = getMoves(fromSquare);
    return checkLegalMoves(fromSquare, pseudoMoves);
}

std::vector<Move> Board::getLegalCaptures(int fromSquare) {
    if (fromSquare < 0 || fromSquare >= 64) return {};

    const Piece* piece = getPieceAt(fromSquare);
    if (!piece) return {};

    std::vector<Move> pseudoMoves = getMoves(fromSquare);
    std::vector<Move> pseudoCaptures;
    pseudoCaptures.reserve(pseudoMoves.size());
    for (const Move& m : pseudoMoves) {
        if (m.capture || m.isPromotion) pseudoCaptures.push_back(m);
    }
    return checkLegalMoves(fromSquare, pseudoCaptures);
}

std::vector<Move> Board::checkLegalMoves(int fromSquare,const std::vector<Move>& moves) {
    std::vector<Move> legalMoves;

    const Piece* movingPiece = getPieceAt(fromSquare);
    if (!movingPiece) return legalMoves;
    const Color movingColor = movingPiece->color;

    Color enemy = (movingColor == Color::White)? Color::Black : Color::White;

    for (const Move& m : moves) {
        Undo u=applyMoveNoCheck(fromSquare, m.square);

        const Piece* king = getKing(movingColor);
        if (!king) {
            undoMove(u);
            continue;
        }

        if (!isSquareAttacked(king->square, enemy)) {
            legalMoves.push_back(m);
        }
        undoMove(u);  
    }

    return legalMoves;
}

std::vector<Move> Board::getKingMoves(const Piece& piece) const{
    std::vector<Move> moves;
    std::vector<int> directions={-8,8,-1,1,7,-9,9,-7};
    for(int dir :directions){
        int targetSquare = piece.square + dir;
        if(0>(targetSquare)|| targetSquare>=64){
            continue;
        }

        // Prevent rank wraparound for horizontal and diagonal king moves.
        if (std::abs((targetSquare % 8) - (piece.square % 8)) > 1) {
            continue;
        }
        const Piece* targetPiece = getPieceAt(targetSquare);
        if(targetPiece){
            if(targetPiece->color != piece.color){
                moves.push_back({targetSquare, true});
            }
        }else{
            moves.push_back({targetSquare,false});
        }
    }
    if(piece.movesMade==0 && !isSquareAttacked(piece.square, piece.color==Color::White ? Color::Black : Color::White)){ //King cant pass through checked squares and cant be checked at end.
        if(piece.color == Color::White){
            if(getPieceAt(61)== nullptr && getPieceAt(62)== nullptr){
                const Piece* rook = getPieceAt(63);
                if(rook && rook->type == PieceType::Rook && rook->movesMade==0 && !isSquareAttacked(62, Color::Black) && !isSquareAttacked(61, Color::Black)){
                    moves.push_back({62, false});//castling king side.
                }
            }
            if(getPieceAt(59)== nullptr && getPieceAt(58)== nullptr && getPieceAt(57)== nullptr && !isSquareAttacked(58, Color::Black) && !isSquareAttacked(59, Color::Black)){
                const Piece* rook = getPieceAt(56);
                if(rook && rook->type == PieceType::Rook && rook->movesMade==0){
                    moves.push_back({58, false});//castling queen side.
                }
            }
        }
        else{
            if(getPieceAt(5)== nullptr && getPieceAt(6)== nullptr && !isSquareAttacked(6, Color::White)&&!isSquareAttacked(5, Color::White)){
                const Piece* rook = getPieceAt(7);
                if(rook && rook->type == PieceType::Rook && rook->movesMade==0){
                    moves.push_back({6, false});//castling king side.
                }
            }
            if(getPieceAt(1)== nullptr && getPieceAt(2)== nullptr && getPieceAt(3)== nullptr && !isSquareAttacked(2, Color::White) && !isSquareAttacked(3, Color::White)){
                const Piece* rook = getPieceAt(0);
                if(rook && rook->type == PieceType::Rook && rook->movesMade==0){
                    moves.push_back({2, false});//castling queen side.
                }
            }
        }
    }
    return moves;
}
std::vector<Move> Board::getQueenMoves(const Piece& piece) const {
    std::vector<Move> moves;

    std::vector<Move> rookMoves = getRookMoves(piece);
    std::vector<Move> bishopMoves = getBishopMoves(piece);

    moves.insert(moves.end(), rookMoves.begin(), rookMoves.end());
    moves.insert(moves.end(), bishopMoves.begin(), bishopMoves.end());

    return moves;
}

std::vector<Move> Board::getBishopMoves(const Piece& piece) const {
    std::vector<Move> moves;

    static const int directions[4] = { 7, 9, -7, -9 };

    for (int dir : directions) {
        int sq = piece.square;

        while (true) {
            int prev = sq;
            sq += dir;

            if (sq < 0 || sq >= 64)break;

            if (std::abs(sq%8 - prev%8) != 1) break;

            const Piece* p = getPieceAt(sq);
            if (p) {
                if (p->color != piece.color)
                    moves.push_back({sq, true});
                break;
            }

            moves.push_back({sq, false});
        }
    }

    return moves;
}
std::vector<Move> Board::getKnightMoves(const Piece& piece) const{
    std::vector<Move> moves;
    std::vector<int> directions ={ -17, -15, -10, -6, 6, 10, 15, 17 };
    for(int dir :directions){
        int targetSquare = piece.square + dir;
        int coll=targetSquare % 8;
        if(0>(targetSquare)|| targetSquare>=64 || piece.square %8 -coll >2 || coll - piece.square %8 >2){
            continue;
        }
        const Piece* targetPiece = getPieceAt(targetSquare);
        if(targetPiece){
            if(targetPiece->color != piece.color){
                moves.push_back({targetSquare, true});
            }
        }else{
            moves.push_back({targetSquare, false});
        }
    }
    return moves;
}


std::vector<Move> Board::getRookMoves(const Piece& piece) const {
    std::vector<Move> moves;
    std::vector<int> directions ={-8,8,-1,1};
    for(int dir :directions){
        int currentSquare = piece.square;
        while(true){
            currentSquare += dir;
            if(0>(currentSquare)|| currentSquare>=64){
                break;
            }

            if(dir == -1 || dir == 1){
                if(currentSquare /8 != piece.square /8){
                    break;
                }
            }
            const Piece* targetPiece = getPieceAt(currentSquare);
            if(targetPiece){
                if(targetPiece->color != piece.color){
                    moves.push_back({currentSquare, true});
                }
                break;
            }
            moves.push_back({currentSquare, false});
        }
    }
    return moves;

}
std::vector<Move> Board::getPawnMoves(const Piece& pawn) const {
    std::vector<Move> moves;

    int row = pawn.square / 8;
    int col = pawn.square % 8;

    int dir = (pawn.color == Color::White) ? -1 : +1;
    int startRow = (pawn.color == Color::White) ? 6 : 1;

    int oneStepRow = row + dir;
    int oneStepSq = oneStepRow * 8 + col;

    if (oneStepRow >= 0 && oneStepRow < 8 && !getPieceAt(oneStepSq)) {
        if(oneStepRow==0 || oneStepRow==7){
            moves.push_back({oneStepSq, false, true});
        }
        else{
            moves.push_back({oneStepSq, false, false});
        }
        
        if (row == startRow) {
            int twoStepSq = (row + 2 * dir) * 8 + col;
            if (!getPieceAt(twoStepSq)) {
                moves.push_back({twoStepSq, false});
            }
        }
    }

    for (int dc : {-1, 1}) {
        int nr = row + dir;
        int nc = col + dc;
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            int targetSq = nr * 8 + nc;
            const Piece* target = getPieceAt(targetSq);
            if (target && target->color != pawn.color) {
                if(nr==7 || nr ==0){
                    moves.push_back({targetSq, true, true});
                }
                else{
                    moves.push_back({targetSq, true, false});
                }
                
            }
        }
    }
    if((pawn.color == Color::White && row ==3) || (pawn.color == Color::Black && row ==4)){
       for (int dc : {-1, 1}) {
            int nc = col + dc;
            if (nc < 0 || nc >= 8) continue;

            int nr = row + dir;
            if (nr < 0 || nr >= 8) continue;

            int targetSq = nr * 8 + nc;
            if (targetSq == enPassantSquare) {
                moves.push_back({targetSq, true});
            }
        }
    }

    return moves;
}

bool Board::makeMove(int fromSquare, int toSquare) {
    std::vector<Move> legalMoves = getLegalMoves(fromSquare);
    bool isLegal = false;

    for (const auto& m : legalMoves) {
        if (m.square == toSquare) {
            isLegal = true;
            break;
        }
    }
    if (!isLegal) return false;

    Undo x=applyMoveNoCheck(fromSquare, toSquare);
    if (x.movedIndex==-1) return false;
    return true;
}

Undo Board::makeMoveWithUndo(int fromSquare, int toSquare){
    std::vector<Move> legalMoves = getLegalMoves(fromSquare);
    bool isLegal = false;

    for (const Move& m : legalMoves) {
        if (m.square == toSquare) {
            isLegal = true;
            break;
        }
    }
    Undo u;
    u.movedIndex=-1;
    if (!isLegal) return u;

    Undo x=applyMoveNoCheck(fromSquare, toSquare);
    if (x.movedIndex==-1) return u;
    return x;

}

Undo Board::applyMoveNoCheck(int fromSquare, int toSquare){
    Undo u{};
    u.movedIndex = -1;
    u.oldEnPassantSquare = enPassantSquare;
    u.isPromotion=false;

    int movingIndex = squares[fromSquare].pieceIndex;
    if (movingIndex == -1) return u;

    u.movedIndex = movingIndex;
    u.oldSquare = fromSquare;

    PieceType movingType = pieces[movingIndex].type;
    Color movingColor = pieces[movingIndex].color;
    if (movingType == PieceType::Pawn) {
        if(toSquare == enPassantSquare){
            int capSq = (movingColor == Color::White)? toSquare + 8: toSquare - 8;

            int capIdx = squares[capSq].pieceIndex;

            if (capIdx != -1) {
                u.wasCapture = true;
                u.capturedPiece = pieces[capIdx];
                u.capturedIndex = capIdx;

                currentEval += (u.capturedPiece.color == Color::White) ? -u.capturedPiece.value : u.capturedPiece.value;

                int last = pieces.size() - 1;

                if (capIdx != last) {
                    std::swap(pieces[capIdx], pieces[last]);
                    squares[pieces[capIdx].square].pieceIndex = capIdx;
                }

                pieces.pop_back();
                squares[capSq].pieceIndex = -1;
            }
        }
        if(toSquare/8==0 || toSquare/8==7){ //promotion
            u.isPromotion=true;
            pieces[movingIndex].type=PieceType::Queen; //always queen for now. 
            pieces[movingIndex].value=9;
            currentEval+=pieces[movingIndex].color==Color::White ? 8 : -8;
        }
    }

    int capIdx = squares[toSquare].pieceIndex;

    if (capIdx != -1){ //is capture
        u.wasCapture = true;

        // save piece
        u.capturedPiece = pieces[capIdx];
        currentEval+=pieces[capIdx].color==Color::White ? -pieces[capIdx].value : +pieces[capIdx].value;
        u.capturedIndex = capIdx;

        int last = pieces.size() - 1;

        // swap-pop manually
        if (capIdx != last)
        {
            std::swap(pieces[capIdx], pieces[last]);
            squares[pieces[capIdx].square].pieceIndex = capIdx;
        }

        pieces.pop_back();
        squares[toSquare].pieceIndex = -1;

        if (movingIndex == last)
        {
            movingIndex = capIdx;
            u.movedIndex = capIdx;
        }
    }

    auto moveIndex = [&](int idx, int from, int to, bool incMoves){
        squares[from].pieceIndex = -1;
        squares[to].pieceIndex = idx;

        pieces[idx].square = to;
        if (incMoves) pieces[idx].movesMade++;
    };


    if (movingType == PieceType::King && std::abs(toSquare - fromSquare) == 2){ // castlng
        u.wasCastling = true;
        if (toSquare == 62) { u.rookOldSquare = 63; u.rookIndex = squares[63].pieceIndex; moveIndex(u.rookIndex, 63,61,true); }
        else if (toSquare == 58) { u.rookOldSquare = 56; u.rookIndex = squares[56].pieceIndex; moveIndex(u.rookIndex, 56,59,true); }
        else if (toSquare == 6)  { u.rookOldSquare = 7;  u.rookIndex = squares[7].pieceIndex;  moveIndex(u.rookIndex, 7,5,true); }
        else if (toSquare == 2)  { u.rookOldSquare = 0;  u.rookIndex = squares[0].pieceIndex;  moveIndex(u.rookIndex, 0,3,true); }
    }

    
    moveIndex(movingIndex, fromSquare, toSquare, true);
    if (movingType == PieceType::King) {
        if (movingColor == Color::White) whiteKingSquare = toSquare;
        else blackKingSquare = toSquare;
    }

    
    enPassantSquare = -1;
    if (movingType == PieceType::Pawn && std::abs(toSquare - fromSquare) == 16) enPassantSquare = (fromSquare + toSquare) / 2;

    return u;
}


const Piece* Board::getKing(Color color) const {
    int sq = (color == Color::White) ? whiteKingSquare : blackKingSquare;
    const Piece* cached = getPieceAt(sq);
    if (cached && cached->type == PieceType::King && cached->color == color) {
        return cached;
    }
    // Fallback for safety if cache ever desynchronizes.
    for (const Piece& p : pieces) {
        if (p.type == PieceType::King && p.color == color) return &p;
    }
    return nullptr;
}

bool Board::isSquareAttacked(int square, Color byColor) const {
    if (square < 0 || square >= 64) return false;

    const int row = square / 8;
    const int col = square % 8;

    auto hasAttacker = [&](int r, int c, PieceType t1, PieceType t2 = PieceType::None) {
        if (r < 0 || r >= 8 || c < 0 || c >= 8) return false;
        const Piece* p = getPieceAt(r * 8 + c);
        if (!p || p->color != byColor) return false;
        return p->type == t1 || p->type == t2;
    };

    // Pawn attacks on this square.
    if (byColor == Color::White) {
        if (hasAttacker(row + 1, col - 1, PieceType::Pawn)) return true;
        if (hasAttacker(row + 1, col + 1, PieceType::Pawn)) return true;
    } else {
        if (hasAttacker(row - 1, col - 1, PieceType::Pawn)) return true;
        if (hasAttacker(row - 1, col + 1, PieceType::Pawn)) return true;
    }

    // Knight attacks.
    static const int kKnightDelta[8][2] = {
        {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
        {1, -2}, {1, 2}, {2, -1}, {2, 1}
    };
    for (const auto& d : kKnightDelta) {
        if (hasAttacker(row + d[0], col + d[1], PieceType::Knight)) return true;
    }

    // King attacks.
    static const int kKingDelta[8][2] = {
        {-1, -1}, {-1, 0}, {-1, 1},
        {0, -1},           {0, 1},
        {1, -1},  {1, 0},  {1, 1}
    };
    for (const auto& d : kKingDelta) {
        if (hasAttacker(row + d[0], col + d[1], PieceType::King)) return true;
    }

    // Bishop/Queen rays.
    static const int kDiagDirs[4][2] = {{-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
    for (const auto& d : kDiagDirs) {
        int r = row + d[0];
        int c = col + d[1];
        while (r >= 0 && r < 8 && c >= 0 && c < 8) {
            const Piece* p = getPieceAt(r * 8 + c);
            if (p) {
                if (p->color == byColor && (p->type == PieceType::Bishop || p->type == PieceType::Queen)) {
                    return true;
                }
                break;
            }
            r += d[0];
            c += d[1];
        }
    }

    // Rook/Queen rays.
    static const int kOrthoDirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (const auto& d : kOrthoDirs) {
        int r = row + d[0];
        int c = col + d[1];
        while (r >= 0 && r < 8 && c >= 0 && c < 8) {
            const Piece* p = getPieceAt(r * 8 + c);
            if (p) {
                if (p->color == byColor && (p->type == PieceType::Rook || p->type == PieceType::Queen)) {
                    return true;
                }
                break;
            }
            r += d[0];
            c += d[1];
        }
    }

    return false;
}
int Board::getCurrentEvaluation() const{
    return currentEval;
}
void Board::undoMove(const Undo& u) {
    if (u.movedIndex < 0) return;

    enPassantSquare = u.oldEnPassantSquare;

    // restore moved piece
    Piece& moved = pieces[u.movedIndex];
    int curSq = moved.square;
    squares[curSq].pieceIndex = -1;

    moved.square = u.oldSquare;
    moved.movesMade--;
    if (moved.type == PieceType::King) {
        if (moved.color == Color::White) whiteKingSquare = u.oldSquare;
        else blackKingSquare = u.oldSquare;
    }
    if(u.isPromotion){
        pieces[u.movedIndex].type=PieceType::Pawn;
        pieces[u.movedIndex].value=1;
        currentEval+=pieces[u.movedIndex].color == Color::White ? -8 : 8;
    }

    squares[u.oldSquare].pieceIndex = u.movedIndex;
    if (u.wasCastling && u.rookIndex >= 0) {
        int rookCurSq = pieces[u.rookIndex].square;
        squares[rookCurSq].pieceIndex = -1;

        pieces[u.rookIndex].square = u.rookOldSquare;
        pieces[u.rookIndex].movesMade -= 1;

        squares[u.rookOldSquare].pieceIndex = u.rookIndex;
    }

    // restore capture
    if (u.wasCapture) {
        // Grow by one slot without reading an invalid index.
        pieces.push_back(Piece{});
        int last = (int)pieces.size() - 1;

        if (u.capturedIndex < 0 || u.capturedIndex > last) return;

        // If captured index wasn't the last slot, move the last piece there.
        if (u.capturedIndex != last) {
            pieces[last] = pieces[u.capturedIndex];
            squares[pieces[last].square].pieceIndex = last;
        }

        // Restore captured piece at its original index.
        pieces[u.capturedIndex] = u.capturedPiece;
        squares[u.capturedPiece.square].pieceIndex = u.capturedIndex;
        currentEval+=pieces[u.capturedIndex].color==Color::White ? pieces[u.capturedIndex].value : -pieces[u.capturedIndex].value;
    }



}

Piece Board::removePieceAtIndex(int idx) {
    Piece removed = pieces[idx];
    squares[removed.square].pieceIndex = -1; 
    int last = (int)pieces.size() - 1;

    if (idx != last) {
        std::swap(pieces[idx], pieces[last]);
        squares[pieces[idx].square].pieceIndex = idx;
    }

    pieces.pop_back();
    return removed;
}

bool Board::checkConsistency() const {
    // every square index must match the piece at that index
    for (int sq = 0; sq < 64; ++sq) {
        int idx = squares[sq].pieceIndex;
        if (idx == -1) continue;
        if (idx < 0 || idx >= (int)pieces.size()) return false;
        if (pieces[idx].square != sq) return false;
    }
    // every piece must be pointed to by its square
    for (int i = 0; i < (int)pieces.size(); ++i) {
        int sq = pieces[i].square;
        if (sq < 0 || sq >= 64) return false;
        if (squares[sq].pieceIndex != i) return false;
    }
    return true;
}
