@echo off
emcc engine/board.cpp engine/binding.cpp ^
-s WASM=1 ^
-s MODULARIZE=1 ^
-s EXPORT_ES6=1 ^
-s INITIAL_MEMORY=67108864 ^
-s ALLOW_MEMORY_GROWTH=1 ^
-s EXPORTED_FUNCTIONS="['_getBoardSize','_getSquareColor','_getPieceCount','_getPieceType','_getPieceColor','_getPieceRow','_getPieceCol','_resetBoard','_makeMove','_getLegalMoveCount','_getLegalMoveSquare','_makeRandomBotMove','_makeMiniMaxMove','_initializeHash']" ^
-s EXPORTED_RUNTIME_METHODS="['UTF8ToString']" ^
-o frontend/wasm/board.js

echo Build complete.
pause
