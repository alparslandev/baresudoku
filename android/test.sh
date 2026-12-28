#!/bin/sh
set -e
cd "$(dirname "$0")"
rm -rf build/test
mkdir -p build/test
javac -encoding UTF-8 -d build/test src/com/baresudoku/Sudoku.java src/com/baresudoku/Game.java src/com/baresudoku/Variant.java src/com/baresudoku/SharedPuzzle.java src/com/baresudoku/Lang.java src/com/baresudoku/Texts.java src/com/baresudoku/Explain.java src/com/baresudoku/ExplainTexts.java test/ExplainExamples.java test/SudokuTest.java
java -cp build/test com.baresudoku.SudokuTest "$@"
