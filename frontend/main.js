import createModule from "./wasm/board.js";
const PieceType = {
    1: "Pawn",
    2: "Rook",
    3: "Knight",
    4: "Bishop",
    5: "Queen",
    6: "King"
};

const PieceColor = {
    0: "white",
    1: "black"
};
let gameMode = "player"; // "player" | "bot"

document.getElementById("vsPlayer").addEventListener("click", () => {
    gameMode = "player";
    Module._resetBoard();
    rerender();
    console.log("Mode: Player vs Player");
});

document.getElementById("vsRandomBot").addEventListener("click", () => {
    gameMode = "randomBot";
    Module._resetBoard();
    rerender();
    console.log("Mode: Player vs  random Bot");
});
document.getElementById("vsMiniMaxBot").addEventListener("click", () => {
    gameMode = "minimaxBot";
    Module._resetBoard();
    rerender();
    console.log("Mode: Player vs minimax Bot"); 
});




const boardElement = document.querySelector(".board");

const Module = await createModule();
window.Module = Module;

let draggedPiece = null;
let originSquare = null;
let legalMoves = [];

let turn=0;
let playerColor=0; //0-white,1-black

createBoard(Module);
renderPieces(Module);

setInitialPosition(Module);



function createBoard(Module) {
    const size = Module._getBoardSize();
    boardElement.innerHTML = "";

    for (let row = 0; row < size; row++) {
        for (let col = 0; col < size; col++) {
            const ptr = Module._getSquareColor(row, col);
            const color = Module.UTF8ToString(ptr);

            const square = document.createElement("div");
            square.classList.add("square", color);
            square.dataset.row = row;
            square.dataset.col = col;

            boardElement.appendChild(square);
        }
    }
    Module._initializeHash();
}


function renderPieces(Module) {
    const pieceCount = Module._getPieceCount();

    for (let i = 0; i < pieceCount; i++) {
        const type = Module._getPieceType(i);
        const color = Module._getPieceColor(i);
        const row = Module._getPieceRow(i);
        const col = Module._getPieceCol(i);

        const square = document.querySelector(`.square[data-row='${row}'][data-col='${col}']`);

        if (!square) continue;

        const piece = document.createElement("div");
        piece.classList.add("piece", PieceColor[color]);
        piece.textContent = getPieceSymbol(type, color);
        piece.addEventListener("mousedown", e => {startDrag(e, piece, row, col);});


        square.appendChild(piece);
    }
}

function getPieceSymbol(type, color) {
    const symbols = {
        Pawn:   { white: "♙", black: "♟" },
        Rook:   { white: "♖", black: "♜" },
        Knight: { white: "♘", black: "♞" },
        Bishop: { white: "♗", black: "♝" },
        Queen:  { white: "♕", black: "♛" },
        King:   { white: "♔", black: "♚" }
    };

    return symbols[PieceType[type]][PieceColor[color]];
}
function setInitialPosition(module) {
    module._resetBoard();
    rerender();
}

function startDrag(e, piece, row, col) {
    clearHighlights(); 

    draggedPiece = piece;
    if((turn===0 && piece.classList.contains("black")) || (turn===1 && piece.classList.contains("white"))){
        draggedPiece = null;
        return;
    }

    originSquare = { row, col };

    piece.classList.add("dragging");
    piece.style.pointerEvents = "none";

    legalMoves = getLegalMovesFromEngine(row, col);
    highlightLegalSquares(legalMoves);

    document.addEventListener("mousemove", onDrag);
    document.addEventListener("mouseup", endDrag);
}


function onDrag(e) {
    if (!draggedPiece) return;

    draggedPiece.style.position = "fixed";
    draggedPiece.style.left = e.clientX - 20 + "px";

    draggedPiece.style.top  = e.clientY - 20 + "px";
}
function getLegalMovesFromEngine(row, col) {
    const moves = [];
    const square = row * 8 + col;

    const count = Module._getLegalMoveCount(square);

    for (let i = 0; i < count; i++) {
        const targetSquare = Module._getLegalMoveSquare(i);

        moves.push({
            row: Math.floor(targetSquare / 8),
            col: targetSquare % 8
        });
    }

    return moves;
}

function highlightLegalSquares(moves) {
    moves.forEach(m => {
        const sq = document.querySelector(
            `.square[data-row='${m.row}'][data-col='${m.col}']`
        );
        if (sq) sq.classList.add("legal");
    });
}

function endDrag(e) {
    console.log("From:", originSquare);
    console.log("Legal moves:", legalMoves);


    document.removeEventListener("mousemove", onDrag);
    document.removeEventListener("mouseup", endDrag);

    clearHighlights();

    const dropSquare = document.elementFromPoint(e.clientX, e.clientY)?.closest(".square");
    console.log("To:", dropSquare ? { row: +dropSquare.dataset.row, col: +dropSquare.dataset.col } : null);

    if (!dropSquare) {
        resetDrag();
        return;
    }

    const target = {
        row: +dropSquare.dataset.row,
        col: +dropSquare.dataset.col
    };

    const isLegal = legalMoves.some(
        m => m.row === target.row && m.col === target.col
    );
    console.log("isLegal:", isLegal);
    if (isLegal) {
        const fromSquare = originSquare.row * 8 + originSquare.col;
        const toSquare  = target.row * 8 + target.col;
        const success = Module._makeMove(fromSquare, toSquare);

        if (success) {
            resetDrag();
            clearHighlights();
            turn=1-turn;
            if (gameMode === "randomBot" && turn !== playerColor) {
                setTimeout(() => {
                    Module._makeRandomBotMove(turn);
                    rerender();
                    turn = 1 - turn; // switch back after bot move
                }, 300);
            }
            else if (gameMode === "minimaxBot" && turn !== playerColor) {
                setTimeout(() => {
                    console.log("Hmm. Minimax thinking of moves. ")
                    Module._makeMiniMaxMove(turn);
                    rerender();
                    turn = 1 - turn; // switch back after bot move
                    console.log("Finished thinking!")
                }, 300);
                
            }
            rerender();
            
        } else {
            resetDrag(); 
        }

    } else {
        resetDrag();
        return;
    }
}
function clearHighlights() {
    document
        .querySelectorAll(".square.legal")
        .forEach(sq => sq.classList.remove("legal"));
}

function resetDrag() {
    if (!draggedPiece) return;
    clearHighlights();

    draggedPiece.style.position = "";
    draggedPiece.style.left = "";
    draggedPiece.style.top = "";
    draggedPiece.style.pointerEvents = ""; 
    draggedPiece.classList.remove("dragging");

    draggedPiece = null;
    originSquare = null;
    legalMoves = [];
}



function rerender() {
    document.querySelectorAll(".piece").forEach(p => p.remove());
    renderPieces(Module);
}

