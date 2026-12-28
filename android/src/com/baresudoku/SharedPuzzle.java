package com.baresudoku;

final class SharedPuzzle {
    static final int EASY_CLUES = 37;

    final int[] given;
    final int[] solution;
    final int level;
    final int rating;

    private SharedPuzzle(int[] given, int[] solution, int level, int rating) {
        this.given = given;
        this.solution = solution;
        this.level = level;
        this.rating = rating;
    }

    static int[] parse(String text) {
        int[] values = new int[81];
        int n = 0;
        for (int i = 0; i < text.length(); i++) {
            char ch = text.charAt(i);
            if (ch != '.' && (ch < '0' || ch > '9')) continue;
            if (n == 81) return null;
            values[n++] = ch == '.' ? 0 : ch - '0';
        }
        if (n != 81) return null;
        for (int a = 0; a < 81; a++) {
            if (values[a] == 0) continue;
            for (int b = a + 1; b < 81; b++) if (values[a] == values[b] && Sudoku.sees(a, b)) return null;
        }
        return values;
    }

    static SharedPuzzle read(int[] given) {
        Sudoku engine = new Sudoku();
        if (engine.countSolutions(given, 2) != 1) return null;
        int[] solution = engine.found;
        int rating = engine.rate(given);
        if (rating < 0) return null;
        int clues = 0;
        for (int v : given) if (v != 0) clues++;
        int order = engine.rateOrder;
        int level = rating >= Sudoku.MASTER_RATING ? 4 : order >= 3 ? 3 : order >= 1 ? 2 : clues >= EASY_CLUES ? 0 : 1;
        return new SharedPuzzle(given, solution, level, rating);
    }
}
