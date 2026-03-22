//see all possible futures and choose best move based on material count. 
#include "board.h"
#include <algorithm>
#include <random>
#include <cstdint>
#include <vector>


int getNumForPiece(const Piece& p);
uint64_t getCastleNum(const Board& b);
void initializeZobrist();
int getEnPassantHashIndex(int enPassantSquare);
uint64_t getCurrHash(const Board& b ,Color c);
int scoreMove(const Board& b, const BotMove& m, const BotMove& tt, int ply);
int quiescene(Board& board, Color color, int alpha, int depth, int beta, uint64_t hash, int ply);
static void updateKillers(const BotMove& m, int ply);
static void updateHistory(const BotMove& m, int depth);
constexpr int kQuiescenceDepth = 6; //depth after stop looking for moves with captures

enum class TTBound {
    Exact, // exact score
    Lower, //at least this score
    Upper //at most this score. 
};

struct TTEntry {
    uint64_t key = 0;
    bool used = false;
    bool isQ = false; // false=minimax entry, true=quiescence entry
    int value;
    int depth;
    TTBound bound;
    int bestFrom = -1;
    int bestTo = -1;
    int gen;
};
struct moveScore{
    BotMove move;
    int score;
};

uint64_t zTable[64][12];
uint64_t whiteTurn;
uint64_t zCastle[16];
uint64_t zEnPassant[65];
int history[64][64];
constexpr int kMaxPly = 128;
BotMove killers[kMaxPly][2];
int currentGen=0;
constexpr size_t kTTSize = 1u << 20; // 1,048,576 entries
constexpr int kTTReplaceMargin = 3; //editable
std::vector<TTEntry> table(kTTSize);

static size_t ttIndex(uint64_t hash) {
    return static_cast<size_t>(hash) & (kTTSize - 1); // extracts lowest 20 bits. 
}

static TTEntry* ttProbe(uint64_t hash) {  //gets method from table at index by ttIndex. If the hashes match, returns slot else returns nullptr.
    TTEntry& slot = table[ttIndex(hash)];
    if (slot.used && slot.key == hash) return &slot;
    return nullptr;
}

static void ttStore(uint64_t hash, const TTEntry& entry) { // depth-preferred with age-aware replacement.
    TTEntry& slot = table[ttIndex(hash)];
    if (!slot.used || slot.key == hash || entry.depth > slot.depth ||(slot.gen != currentGen && entry.depth + kTTReplaceMargin >= slot.depth)) {
        slot = entry;
        slot.key = hash;
        slot.used = true;
    }
}

static void ttClear() {
    for (TTEntry& e : table) e.used = false;
}

static std::vector<BotMove> collectLegalMovesForColor(Board& board, Color color, bool capturesOnly) {
    std::vector<BotMove> allMoves;
    allMoves.reserve(64);
    for (const Piece& piece : board.pieces) {
        if (piece.color != color) continue;
        auto moves = capturesOnly ? board.getLegalCaptures(piece.square) : board.getLegalMoves(piece.square);
        for (const auto& m : moves) {
            allMoves.push_back({piece.square, m.square,m.capture});
        }
    }
    return allMoves;
}


int minimax(Board& board, Color color, int depth, int alpha, int beta, uint64_t hash, int ply){ //alpha is best garanteed score. Beta is worst score before opponent switches. 
    const int alphaOrig = alpha;
    const int betaOrig = beta;
    BotMove ttMove{-1, -1};
    TTEntry* tt = ttProbe(hash);
    if (tt && !tt->isQ && tt->depth >= depth) {
        const TTEntry& e = *tt;
        ttMove = {e.bestFrom, e.bestTo};
        if (e.bound == TTBound::Exact) {
            return e.value;
        }
        if (e.bound == TTBound::Lower) { 
            alpha = std::max(alpha, e.value);//calculate new alpha as score could be higher
        } else {
            beta = std::min(beta, e.value); // lower beta as we might know that worst score is lower. 
        }
        if (alpha >= beta) {
            return e.value;
        }
    }

    if (depth == 0) {
        return quiescene(board, color, alpha, kQuiescenceDepth, beta, hash, ply+1);
    }

    std::vector<BotMove> allMoves = collectLegalMovesForColor(board, color, false);
    if(allMoves.empty()){
        if(board.isSquareAttacked((board.getKing(color)->square), (color == Color::White ? Color::Black : Color::White))){
            return -100000 + depth;
        } else {
            return 0;
        }
    }

    std::vector<moveScore> scored;
    scored.reserve(allMoves.size());
    for (const auto& m : allMoves) scored.push_back({m, scoreMove(board, m, ttMove, ply)});

    std::sort(scored.begin(), scored.end(),[](const moveScore& a, const moveScore& b){ return a.score > b.score; });

    int bestEval = -1000000000;
    BotMove bestMoveAtNode{-1, -1};

    uint64_t starthash=hash;
    uint64_t castleHash=getCastleNum(board);
    int eval;

    for(moveScore ms : scored){
        BotMove move=ms.move;
        Undo undo = board.applyMoveNoCheck(move.from, move.to);
        if (undo.movedIndex == -1) continue;
        hash=hash^zEnPassant[getEnPassantHashIndex(undo.oldEnPassantSquare)];
        hash=hash^whiteTurn;

        hash=hash^zTable[move.from][getNumForPiece(*board.getPieceAt(move.to))];

        if(undo.wasCapture){ 
            
            hash=hash^zTable[undo.capturedPiece.square][getNumForPiece(undo.capturedPiece)];
        }
        if (undo.wasCastling && undo.rookIndex >= 0) {
            const Piece& rookAfter = board.pieces[undo.rookIndex];
            hash = hash ^ zTable[undo.rookOldSquare][getNumForPiece(rookAfter)];
            hash = hash ^ zTable[rookAfter.square][getNumForPiece(rookAfter)];
        }
        hash=hash^castleHash;

        hash=hash^zEnPassant[getEnPassantHashIndex(board.enPassantSquare)]; 
        hash=hash^zTable[move.to][getNumForPiece(*board.getPieceAt(move.to))];
        hash=hash^getCastleNum(board);

        eval = -minimax(board, (color == Color::White ? Color::Black : Color::White), depth-1, -beta, -alpha, hash, ply+1);
        hash=starthash;
        board.undoMove(undo);
        if(eval > bestEval){
            bestEval = eval;
            bestMoveAtNode = move;
        }
        
        // Alpha-beta pruning
        alpha = std::max(alpha, bestEval);
        if(beta <= alpha){ // Beta cutoff
            if(!move.capture){
                updateKillers(move,ply); //updates most recent beta cutoff. 
                updateHistory(move,depth); //update history. 
            }
            
            break; 
        }
    }

    TTEntry entry;
    entry.isQ = false;
    entry.value = bestEval;
    entry.depth = depth;
    entry.gen = currentGen;
    if (bestEval <= alphaOrig) {
        entry.bound = TTBound::Upper; //change upper
    } else if (bestEval >= betaOrig) {
        entry.bound = TTBound::Lower; //change lower
    } else {
        entry.bound = TTBound::Exact;
    }
    entry.bestFrom = bestMoveAtNode.from; //best move at given entry. 
    entry.bestTo = bestMoveAtNode.to;

    ttStore(starthash, entry);

    return bestEval;
}

BotMove findBestMove(Board& board, int depth, Color color) {
    std::vector<BotMove> allMoves = collectLegalMovesForColor(board, color, false);
    currentGen++;
    uint64_t starthash=getCurrHash(board,color);
    uint64_t hash=starthash;
    uint64_t castleHash=getCastleNum(board);
    BotMove ttMove{-1, -1};
    TTEntry* rootTt = ttProbe(starthash);
    if (rootTt && !rootTt->isQ) {
        ttMove = {rootTt->bestFrom, rootTt->bestTo};
    }

    BotMove bestMove{-1,-1};
    int bestScore = -1000000000;
    int score;

    std::vector<moveScore> scored;
    scored.reserve(allMoves.size());
    for (const auto& m : allMoves) scored.push_back({m, scoreMove(board, m, ttMove, 0)});

    std::sort(scored.begin(), scored.end(),[](const moveScore& a, const moveScore& b){ return a.score > b.score; });


    for(moveScore ms : scored){
        BotMove m=ms.move;
        Undo u = board.applyMoveNoCheck(m.from, m.to);
        if (u.movedIndex == -1) continue;
        hash=hash^zEnPassant[getEnPassantHashIndex(u.oldEnPassantSquare)];
        hash=hash^whiteTurn;

        hash=hash^zTable[m.from][getNumForPiece(*board.getPieceAt(m.to))];

        if(u.wasCapture) hash=hash^zTable[u.capturedPiece.square][getNumForPiece(u.capturedPiece)];
        if (u.wasCastling && u.rookIndex >= 0) {
            const Piece& rookAfter = board.pieces[u.rookIndex];
            hash = hash ^ zTable[u.rookOldSquare][getNumForPiece(rookAfter)];
            hash = hash ^ zTable[rookAfter.square][getNumForPiece(rookAfter)];
        }
        hash=hash^castleHash;

        hash=hash^zEnPassant[getEnPassantHashIndex(board.enPassantSquare)]; 
        hash=hash^zTable[m.to][getNumForPiece(*board.getPieceAt(m.to))];
        hash=hash^getCastleNum(board);

        TTEntry* tt = ttProbe(hash);
        if (tt && !tt->isQ && tt->depth >= depth - 1 && tt->bound == TTBound::Exact) {
            score = tt->value;
        } else {
            score = -minimax(board, (color == Color::White ? Color::Black : Color::White), depth - 1, -1000000000, 1000000000, hash, 0);
        }

        board.undoMove(u);
        hash=starthash;

        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
        }
    }
    return bestMove;
}

int scoreMove(const Board& b, const BotMove& m, const BotMove& tt, int ply) {
    if (m.from == tt.from && m.to == tt.to) return 1000000; // if best move priority
    const Piece* victim = b.getPieceAt(m.to);
    if (victim) {
        const Piece* attacker = b.getPieceAt(m.from);
        return 100000 + (victim->value - (attacker ? attacker->value : 0)); //if can take piece. 
    }
    int s=history[m.from][m.to]; //small history of beta cutoffs
    int plyIdx = ply;
    if (plyIdx < 0) plyIdx = 0;
    if (plyIdx >= kMaxPly) plyIdx = kMaxPly - 1;
    if (m.to==killers[plyIdx][0].to && m.from==killers[plyIdx][0].from) s += 50000; //most recent beta cutoff
    if (m.to==killers[plyIdx][1].to && m.from==killers[plyIdx][1].from) s += 40000; //least recent beta cutoff
    return s;
}



int quiescene(Board& board, Color color, int alpha, int depth, int beta, uint64_t hash, int ply){ //alpha is best garunteed score. Beta is worst score before opponent switches. 
    const int alphaOrig = alpha;
    const int betaOrig = beta;
    BotMove ttMove{-1, -1};

    int standPat = (color == Color::White) ? board.getCurrentEvaluation() : -board.getCurrentEvaluation();
    if (standPat >= beta){
        return standPat;
    }

    if (standPat > alpha) alpha = standPat;

    if (depth <= 0){
        return alpha;
    }

    TTEntry* tt = ttProbe(hash);
    if (tt && tt->isQ && tt->depth >= depth) {
        const TTEntry& e = *tt;
        ttMove = {e.bestFrom, e.bestTo};
        if (e.bound == TTBound::Exact) {
            return e.value;
        }
        if (e.bound == TTBound::Lower) { 
            alpha = std::max(alpha, e.value);//calculate new alpha as score could be higher
        } else {
            beta = std::min(beta, e.value); // lower beta as we might now that worst score is lower. 
        }
        if (alpha >= beta) {
            return e.value;
        }
    }
    std::vector<BotMove> allMoves = collectLegalMovesForColor(board, color, true);

    if(allMoves.empty()){
        return alpha;
    }
    int bestEval = -1000000000;
    BotMove bestMoveAtNode{-1, -1};

    uint64_t starthash=hash;
    uint64_t castleHash=getCastleNum(board);
    int eval;
    std::vector<moveScore> scored;
    scored.reserve(allMoves.size());
    for (const auto& m : allMoves) scored.push_back({m, scoreMove(board, m, ttMove, 0)});

    std::sort(scored.begin(), scored.end(),[](const moveScore& a, const moveScore& b){ return a.score > b.score; });

    for(moveScore sm : scored){
        BotMove move=sm.move;
        Undo undo = board.applyMoveNoCheck(move.from, move.to);
        if (undo.movedIndex == -1) continue;
        hash=hash^zEnPassant[getEnPassantHashIndex(undo.oldEnPassantSquare)];
        hash=hash^whiteTurn;

        hash=hash^zTable[move.from][getNumForPiece(*board.getPieceAt(move.to))];

        if(undo.wasCapture){ 
            
            hash=hash^zTable[undo.capturedPiece.square][getNumForPiece(undo.capturedPiece)];
        }
        if (undo.wasCastling && undo.rookIndex >= 0) {
            const Piece& rookAfter = board.pieces[undo.rookIndex];
            hash = hash ^ zTable[undo.rookOldSquare][getNumForPiece(rookAfter)];
            hash = hash ^ zTable[rookAfter.square][getNumForPiece(rookAfter)];
        }
        hash=hash^castleHash;

        hash=hash^zEnPassant[getEnPassantHashIndex(board.enPassantSquare)]; 
        hash=hash^zTable[move.to][getNumForPiece(*board.getPieceAt(move.to))];
        hash=hash^getCastleNum(board);

        eval =-quiescene(board, color == Color::White ? Color::Black : Color::White, -beta, depth-1, -alpha, hash, ply+1);
        hash=starthash;
        board.undoMove(undo);
        if(eval > bestEval){
            bestEval = eval;
            bestMoveAtNode = move;
        }
        
        // Alpha-beta pruning
        alpha = std::max(alpha, bestEval);
        if(beta <= alpha){
            break; // Beta cutoff
        }
    }

    TTEntry entry;
    entry.isQ = true;
    entry.value = bestEval;
    entry.depth = depth;
    if (bestEval <= alphaOrig) {
        entry.bound = TTBound::Upper; //change upper
    } else if (bestEval >= betaOrig) {
        entry.bound = TTBound::Lower; //change lower
    } else {
        entry.bound = TTBound::Exact;
    }
    entry.bestFrom = bestMoveAtNode.from; //best move at given entry. 
    entry.bestTo = bestMoveAtNode.to;
    entry.gen = currentGen;

    ttStore(starthash, entry);

    return bestEval;
}


static void updateKillers(const BotMove& m, int ply){
    int plyIdx = ply;
    if (plyIdx < 0) plyIdx = 0;
    if (plyIdx >= kMaxPly) plyIdx = kMaxPly - 1;
    if(killers[plyIdx][0].to!=m.to || killers[plyIdx][0].from!=m.from){
        killers[plyIdx][1]=killers[plyIdx][0];
        killers[plyIdx][0] = m;
    }
}
static void updateHistory(const BotMove& m, int depth) {
    history[m.from][m.to] += depth * depth;
}

uint64_t random64() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dist;

    return dist(gen);
}


void initializeZobrist(){
    for(int i=0; i<64; i++){
        zEnPassant[i]=random64();
        for(int j=0; j<12; j++){
            zTable[i][j]=random64();
        }
    }
    zEnPassant[64]=random64();
    whiteTurn=random64();
    for(int i=0;i<16;++i) zCastle[i]=random64();
    ttClear();
}

uint64_t getCurrHash(const Board& b ,Color c){
    uint64_t h=0;
    for(int i=0; i<64; i++){
        const Piece* p = b.getPieceAt(i);
        if(p){
            h=h^zTable[i][getNumForPiece(*p)];
        }
    }

    if(c==Color::White){
        h= h^whiteTurn;
    }
    h=h ^ zEnPassant[getEnPassantHashIndex(b.enPassantSquare)];
    h=h^getCastleNum(b);
    return h;
    
}

uint64_t getCastleNum(const Board& b){
    const Piece* k=b.getKing(Color::White);
    int h=0;
    const Piece* p;

    if(k && k->square==60 && k->movesMade==0){
        p=b.getPieceAt(56);
        if(p && p->type==PieceType::Rook && p-> movesMade==0 && p->color==Color::White){
            h|=1;
        }
        p=b.getPieceAt(63);
        if(p && p->type==PieceType::Rook && p-> movesMade==0 && p->color==Color::White){
            h|=2;
        }
    }

    k=b.getKing(Color::Black);

    if(k && k->square==4 && k->movesMade==0){
        p=b.getPieceAt(0);
        if(p && p->type==PieceType::Rook && p-> movesMade==0 && p->color==Color::Black){
            h|=4;
        }
        p=b.getPieceAt(7);
        if(p && p->type==PieceType::Rook && p-> movesMade==0 && p->color==Color::Black){
            h|=8;
        }
    }
    return zCastle[h];
}

int getNumForPiece(const Piece& p){
    PieceType t=p.type;
    int x;
    switch(t){
        case PieceType::Pawn:
            x=0;
            break;
        case PieceType::Knight:
            x=2;
            break;
        case PieceType::Bishop: 
            x=4;
            break;
        case PieceType::Rook: 
            x=6;
            break;
        case PieceType::Queen: 
            x=8;
            break;
        case PieceType::King: 
            x=10;
            break;
        default:
            return -1;
    }
    if(p.color==Color::Black) return x+1;
    return x;
}

int getEnPassantHashIndex(int enPassantSquare){
    return (enPassantSquare >= 0 && enPassantSquare < 64) ? enPassantSquare : 64;
}

// add undoMove
// Fix check.

// add move stacks

// add Zobrist hashing
