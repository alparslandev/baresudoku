package com.baresudoku;

import java.util.ArrayList;

final class Explain {
    static final class Section {
        int tech;
        int unit = -1;
        int cell = -1;
        int digit;
        int first;
        int count;
        final boolean[] key = new boolean[81];
        final boolean[] area = new boolean[81];
        final int[] cands = new int[81];
        final int[] elim = new int[81];
    }

    private static final String[] FISH_NAMES = {"", "", "X-Wing", "Swordfish", "Jellyfish"};
    private static final String GROUP_NAMES = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    private static final String ARROW = "\u2192 ";
    private static final int[] ROW = Sudoku.ROW;
    private static final int[] COL = Sudoku.COL;
    private static final int[] BOX = Sudoku.BOX;
    private static final int[][] UNITS = Sudoku.UNITS;

    private final String[] x = new String[ExplainTexts.KEYS];
    private final ArrayList<Character> capFrom = new ArrayList<>();
    private final ArrayList<String> capTo = new ArrayList<>();
    private Sudoku scratch;
    Sudoku engine;
    final ArrayList<String> lines = new ArrayList<>();
    final ArrayList<Section> sections = new ArrayList<>();
    private boolean[] key;
    private boolean[] area;
    private int[] cands;
    private final int[] removedAt = new int[729];

    private static final class Vals {
        final ArrayList<String> names = new ArrayList<>();
        final ArrayList<String> values = new ArrayList<>();

        Vals put(String name, String value) {
            names.add(name);
            values.add(value);
            return this;
        }

        Vals put(String name, int value) {
            return put(name, Integer.toString(value));
        }

        void reset() {
            names.clear();
            values.clear();
        }
    }

    private static final class Fig {
        int kind;
        int digits;
        int a;
        int b;
        int cellFirst;
        int cellCount;
        int elimFirst;
        int elimCount;
    }

    private static final class Elims {
        int count;
        final int[] cell = new int[1024];
        final int[] mask = new int[1024];
    }

    private static final class Ctx {
        int t;
        Sudoku engine;
        int unit;
        int cell;
        int d;
        int[] values;
        int[] cands;
        int[] elimCell;
        int[] elimDigit;
        int elimCount;
        int[] removedAt;
        int rating;
    }

    private static final class Node {
        final int[] cells = new int[3];
        int count;
        int d;
    }

    private static int bit(int d) {
        return 1 << (d - 1);
    }

    private static int popcount(int m) {
        return Integer.bitCount(m);
    }

    private static int only(int mask) {
        for (int d = 1; d <= 9; d++) if ((mask & bit(d)) != 0) return d;
        return 0;
    }

    private static boolean inUnitCells(int u, int c) {
        for (int k = 0; k < 9; k++) if (UNITS[u][k] == c) return true;
        return false;
    }

    private static String cellName(int c) {
        if (c < 0 || c > 80) return "rNaNcNaN";
        return "r" + (ROW[c] + 1) + "c" + (COL[c] + 1);
    }

    private static String cellList(int[] cells, int from, int n) {
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < n; i++) {
            if (i > 0) b.append(", ");
            b.append(cellName(cells[from + i]));
        }
        return b.toString();
    }

    private static String digitList(int mask) {
        StringBuilder b = new StringBuilder();
        for (int d = 1; d <= 9; d++) {
            if ((mask & bit(d)) == 0) continue;
            if (b.length() > 0) b.append(", ");
            b.append(d);
        }
        return b.toString();
    }

    private static String onlyText(int mask) {
        int d = only(mask);
        return d != 0 ? Integer.toString(d) : "undefined";
    }

    private static boolean letter(char ch) {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
    }

    private static String fill(String text, Vals v) {
        StringBuilder b = new StringBuilder();
        int p = 0;
        int n = text.length();
        while (p < n) {
            char ch = text.charAt(p);
            if (ch == '{') {
                int q = p + 1;
                while (q < n && letter(text.charAt(q))) q++;
                if (q > p + 1 && q < n && text.charAt(q) == '}') {
                    String name = text.substring(p + 1, q);
                    int found = -1;
                    if (v != null) {
                        for (int i = 0; i < v.names.size(); i++) {
                            if (v.names.get(i).equals(name)) {
                                found = i;
                                break;
                            }
                        }
                    }
                    if (found >= 0) b.append(v.values.get(found));
                    else b.append(text, p, q + 1);
                    p = q + 1;
                    continue;
                }
            }
            b.append(ch);
            p++;
        }
        return b.toString();
    }

    private String unitName(int u) {
        if (u < 0 || u > 26) return "undefined";
        if (u < 9) return fill(x[ExplainTexts.X_row], new Vals().put("n", u + 1));
        if (u < 18) return fill(x[ExplainTexts.X_col], new Vals().put("n", u - 8));
        return x[ExplainTexts.X_boxes + u - 18];
    }

    private String inUnit(int u) {
        if (u < 0 || u > 26) return "undefined";
        if (u < 9) return fill(x[ExplainTexts.X_inRow], new Vals().put("n", u + 1));
        if (u < 18) return fill(x[ExplainTexts.X_inCol], new Vals().put("n", u - 8));
        return x[ExplainTexts.X_inBoxes + u - 18];
    }

    private String capital(String text) {
        if (text.length() >= 2 && text.charAt(0) == 'r' && text.charAt(1) >= '0' && text.charAt(1) <= '9') return text;
        if (text.isEmpty()) return text;
        char ch = text.charAt(0);
        for (int i = 0; i < capFrom.size(); i++) {
            if (capFrom.get(i) == ch) return capTo.get(i) + text.substring(1);
        }
        return text;
    }

    private String sayText(int key, Vals v) {
        return capital(fill(x[key], v));
    }

    private void say(int key, Vals v) {
        lines.add(sayText(key, v));
    }

    private void sayArrow(int key, Vals v) {
        lines.add(ARROW + sayText(key, v));
    }

    private void keyCells(int[] cells, int from, int n) {
        for (int i = 0; i < n; i++) if (cells[from + i] >= 0 && cells[from + i] < 81) key[cells[from + i]] = true;
    }

    private void keyCell(int c) {
        if (c >= 0 && c < 81) key[c] = true;
    }

    private void unitCells(int u) {
        if (u < 0 || u > 26) return;
        for (int k = 0; k < 9; k++) area[UNITS[u][k]] = true;
    }

    private static int unitOf(int kind, int cell) {
        return kind == 0 ? ROW[cell] : kind == 1 ? 9 + COL[cell] : 18 + BOX[cell];
    }

    private static int sharedUnits(int[] cells, int n, int[] units) {
        int count = 0;
        int[] list = {ROW[cells[0]], 9 + COL[cells[0]], 18 + BOX[cells[0]]};
        for (int i = 0; i < 3; i++) {
            boolean all = true;
            for (int k = 0; k < n; k++) if (!inUnitCells(list[i], cells[k])) all = false;
            if (all) units[count++] = list[i];
        }
        return count;
    }

    private static int firstShared(int[] cells, int n) {
        int[] units = new int[3];
        return sharedUnits(cells, n, units) > 0 ? units[0] : -1;
    }

    private static int holder(int[] values, int[] cells, int d, int skip) {
        for (int k = 0; k < 9; k++) if (cells[k] != skip && values[cells[k]] == d) return cells[k];
        return -1;
    }

    private static int figuresOf(Sudoku s, Fig[] list) {
        int cell = 0, elim = 0;
        for (int f = 0; f < s.figCount; f++) {
            if (list[f] == null) list[f] = new Fig();
            list[f].kind = s.figKind[f];
            list[f].digits = s.figDigits[f];
            list[f].a = s.figA[f];
            list[f].b = s.figB[f];
            list[f].cellFirst = cell;
            list[f].cellCount = s.figCellEnd[f] - cell;
            list[f].elimFirst = elim;
            list[f].elimCount = s.figElimEnd[f] - elim;
            cell = s.figCellEnd[f];
            elim = s.figElimEnd[f];
        }
        return s.figCount;
    }

    private static void addFigElims(Sudoku s, Fig f, Elims out) {
        for (int k = 0; k < f.elimCount && out.count < 1024; k++) {
            out.cell[out.count] = s.figElimCell[f.elimFirst + k];
            out.mask[out.count] = s.figElimMask[f.elimFirst + k];
            out.count++;
        }
    }

    private static void stepElims(Ctx ctx, Elims out) {
        int[] byCell = new int[81];
        for (int i = 0; i < ctx.elimCount; i++) byCell[ctx.elimCell[i]] |= bit(ctx.elimDigit[i]);
        out.count = 0;
        for (int c = 0; c < 81; c++) {
            if (byCell[c] == 0) continue;
            out.cell[out.count] = c;
            out.mask[out.count] = byCell[c];
            out.count++;
        }
    }

    private void removeLine(Elims el) {
        if (el.count == 0) return;
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < el.count; i++) {
            if (i > 0) b.append(", ");
            b.append(cellName(el.cell[i])).append(" (").append(digitList(el.mask[i])).append(")");
        }
        say(ExplainTexts.X_remove, new Vals().put("list", b.toString()));
    }

    private void removeFig(Sudoku s, Fig f) {
        Elims el = new Elims();
        addFigElims(s, f, el);
        removeLine(el);
    }

    private void hiddenSingle(Ctx ctx) {
        int cell = ctx.cell, d = ctx.d;
        int[] values = ctx.values;
        int u = unitOf(ctx.unit, cell);
        Vals v = new Vals();
        v.put("unit", unitName(u)).put("inUnit", inUnit(u)).put("d", d);
        say(ExplainTexts.X_hiddenIntro, v);
        unitCells(u);
        for (int k = 0; k < 9; k++) {
            int c = UNITS[u][k];
            if (c == cell || values[c] != 0) continue;
            int[][] reasons = {UNITS[ROW[c]], UNITS[9 + COL[c]], UNITS[18 + BOX[c]]};
            int[] keys = {ExplainTexts.X_blockedRow, ExplainTexts.X_blockedCol, ExplainTexts.X_blockedBox};
            boolean said = false;
            for (int i = 0; i < 3; i++) {
                int by = holder(values, reasons[i], d, c);
                if (by < 0) continue;
                v.reset();
                v.put("cell", cellName(c)).put("d", d).put("by", cellName(by));
                say(keys[i], v);
                key[by] = true;
                said = true;
                break;
            }
            if (!said && ctx.removedAt[c * 9 + d - 1] != 0) {
                v.reset();
                v.put("cell", cellName(c)).put("d", d).put("n", ctx.removedAt[c * 9 + d - 1]);
                say(ExplainTexts.X_blockedStep, v);
            }
        }
        v.reset();
        v.put("cell", cellName(cell)).put("d", d);
        say(ExplainTexts.X_hiddenOnly, v);
    }

    private void nakedSingle(Ctx ctx) {
        int cell = ctx.cell, d = ctx.d;
        int[] values = ctx.values;
        Vals v = new Vals();
        v.put("cell", cellName(cell));
        say(ExplainTexts.X_nakedIntro, v);
        int[][] units = {UNITS[ROW[cell]], UNITS[9 + COL[cell]], UNITS[18 + BOX[cell]]};
        int[] many = {ExplainTexts.X_seenRow, ExplainTexts.X_seenCol, ExplainTexts.X_seenBox};
        int[] one = {ExplainTexts.X_seenRowOne, ExplainTexts.X_seenColOne, ExplainTexts.X_seenBoxOne};
        int done = bit(d);
        for (int i = 0; i < 3; i++) {
            int seen = 0;
            for (int e = 1; e <= 9; e++) {
                if ((done & bit(e)) != 0) continue;
                int by = holder(values, units[i], e, cell);
                if (by < 0) continue;
                seen |= bit(e);
                done |= bit(e);
                key[by] = true;
            }
            for (int k = 0; k < 9; k++) area[units[i][k]] = true;
            if (seen != 0) {
                v.reset();
                v.put("digits", digitList(seen));
                say(popcount(seen) == 1 ? one[i] : many[i], v);
            }
        }
        int[] stepDigits = new int[730];
        for (int e = 1; e <= 9; e++) {
            int n = ctx.removedAt[cell * 9 + e - 1];
            if ((done & bit(e)) != 0 || n == 0) continue;
            if (n < 730) stepDigits[n] |= bit(e);
        }
        for (int n = 1; n < 730; n++) {
            if (stepDigits[n] == 0) continue;
            v.reset();
            v.put("n", n).put("digits", digitList(stepDigits[n]));
            say(popcount(stepDigits[n]) == 1 ? ExplainTexts.X_seenStepOne : ExplainTexts.X_seenStep, v);
        }
        v.reset();
        v.put("cell", cellName(cell)).put("d", d);
        say(ExplainTexts.X_nakedOnly, v);
    }

    private void canGo(int u, int d, int[] cells, int from, int n) {
        Vals v = new Vals();
        v.put("inUnit", inUnit(u)).put("unit", unitName(u)).put("d", d).put("cells", cellList(cells, from, n));
        say(ExplainTexts.X_canGo, v);
    }

    private static int[] sorted2(int a, int b) {
        return a < b ? new int[] {a, b} : new int[] {b, a};
    }

    private void locked(Sudoku s, Fig f) {
        int d = only(f.digits);
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        unitCells(f.a);
        canGo(f.a, d, s.figCells, f.cellFirst, f.cellCount);
        Vals v = new Vals();
        if (f.kind == Sudoku.FIG_POINTING) {
            v.put("inLine", inUnit(f.b)).put("line", unitName(f.b)).put("d", d);
            say(ExplainTexts.X_pointing2, v);
            say(ExplainTexts.X_pointing3, v);
        } else {
            v.put("inBox", inUnit(f.b)).put("box", unitName(f.b)).put("inLine", inUnit(f.a)).put("line", unitName(f.a)).put("d", d);
            say(ExplainTexts.X_claiming2, v);
            say(ExplainTexts.X_claiming3, v);
        }
        removeFig(s, f);
    }

    private void subset(Sudoku s, Fig f) {
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        unitCells(f.a);
        Vals v = new Vals();
        v.put("inUnit", inUnit(f.a)).put("unit", unitName(f.a)).put("n", f.cellCount).put("cells", cellList(s.figCells, f.cellFirst, f.cellCount)).put("digits", digitList(f.digits));
        if (f.kind == Sudoku.FIG_NAKED) {
            say(ExplainTexts.X_naked1, v);
            say(ExplainTexts.X_naked2, v);
            say(ExplainTexts.X_naked3, v);
        } else {
            say(ExplainTexts.X_hidden1, v);
            say(ExplainTexts.X_hidden2, v);
            say(ExplainTexts.X_hidden3, v);
        }
        removeFig(s, f);
    }

    private void fish(Sudoku s, Fig f) {
        int d = only(f.digits), type = f.a, base = f.b & 511, cover = f.b >> 9;
        int n = popcount((base << 1) & 511);
        Vals v = new Vals();
        v.put("d", d);
        say(ExplainTexts.X_onlyDigit, v);
        int[] coverUnits = new int[9], baseUnits = new int[9];
        int nc = 0, nb = 0;
        for (int k = 0; k < 9; k++) if ((cover & (1 << k)) != 0) coverUnits[nc++] = (1 - type) * 9 + k;
        for (int l = 0; l < 9; l++) if ((base & (1 << l)) != 0) baseUnits[nb++] = type * 9 + l;
        int[] fins = new int[81];
        int nf = 0;
        for (int i = 0; i < f.cellCount; i++) {
            int c = s.figCells[f.cellFirst + i];
            boolean in = false;
            for (int j = 0; j < nc; j++) if (inUnitCells(coverUnits[j], c)) in = true;
            if (!in) fins[nf++] = c;
        }
        for (int j = 0; j < nb; j++) {
            int[] part = new int[81];
            int np = 0;
            for (int i = 0; i < f.cellCount; i++) if (inUnitCells(baseUnits[j], s.figCells[f.cellFirst + i])) part[np++] = s.figCells[f.cellFirst + i];
            canGo(baseUnits[j], d, part, 0, np);
        }
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        for (int j = 0; j < nc; j++) unitCells(coverUnits[j]);
        v.reset();
        StringBuilder covers = new StringBuilder();
        for (int j = 0; j < nc; j++) {
            if (j > 0) covers.append(", ");
            covers.append(unitName(coverUnits[j]));
        }
        v.put("covers", covers.toString()).put("name", n < 5 ? FISH_NAMES[n] : "undefined").put("n", n).put("d", d).put("fins", cellList(fins, 0, nf));
        if (nf == 0) {
            say(type == 0 ? ExplainTexts.X_fishRows : ExplainTexts.X_fishCols, v);
            say(type == 0 ? ExplainTexts.X_fishFillRows : ExplainTexts.X_fishFillCols, v);
            say(type == 0 ? ExplainTexts.X_fishOutRows : ExplainTexts.X_fishOutCols, v);
        } else {
            say(ExplainTexts.X_finIntro, v);
            say(ExplainTexts.X_finCase1, v);
            say(ExplainTexts.X_finCase2, v);
            say(ExplainTexts.X_finBoth, v);
        }
        removeFig(s, f);
    }

    private void wing(Sudoku s, Fig f, int t) {
        int p = s.figCells[f.cellFirst], a = s.figCells[f.cellFirst + 1], b = s.figCells[f.cellFirst + 2];
        int[] before = cands;
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        Vals v = new Vals();
        v.put("a", cellName(p)).put("b", cellName(a)).put("c", cellName(b)).put("x", onlyText(before[a] & ~f.digits)).put("y", onlyText(before[b] & ~f.digits)).put("z", onlyText(f.digits));
        say(ExplainTexts.X_wing1, v);
        if (t == 4) {
            say(ExplainTexts.X_wing2, v);
            say(ExplainTexts.X_seesNote, null);
            say(ExplainTexts.X_wing3, v);
            say(ExplainTexts.X_wing4, v);
            say(ExplainTexts.X_wing5, v);
            say(ExplainTexts.X_wing6, v);
            say(ExplainTexts.X_wing7, v);
        } else {
            say(ExplainTexts.X_xyz2, v);
            say(ExplainTexts.X_seesNote, null);
            say(ExplainTexts.X_wing3, v);
            say(ExplainTexts.X_xyz4, v);
            say(ExplainTexts.X_wing4, v);
            say(ExplainTexts.X_wing5, v);
            say(ExplainTexts.X_xyz6, v);
        }
        removeFig(s, f);
    }

    private void skyLines(Sudoku s, Fig f, Vals v) {
        say(ExplainTexts.X_sky4, v);
        say(ExplainTexts.X_sky5, v);
        say(ExplainTexts.X_sky6, v);
        say(ExplainTexts.X_sky7, v);
        removeFig(s, f);
    }

    private void skyscraper(Sudoku s, Fig f) {
        int d = only(f.digits);
        int top1 = s.figCells[f.cellFirst], top2 = s.figCells[f.cellFirst + 1], bottom1 = s.figCells[f.cellFirst + 2], bottom2 = s.figCells[f.cellFirst + 3];
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        int shared = firstShared(new int[] {bottom1, bottom2}, 2);
        Vals v = new Vals();
        v.put("d", d).put("a", cellName(top1)).put("b", cellName(top2)).put("c", cellName(bottom1)).put("e", cellName(bottom2)).put("inUnit", inUnit(shared)).put("unit", unitName(shared));
        say(ExplainTexts.X_onlyDigit, v);
        canGo(f.a, d, sorted2(bottom1, top1), 0, 2);
        canGo(f.b, d, sorted2(bottom2, top2), 0, 2);
        skyLines(s, f, v);
    }

    private void kite(Sudoku s, Fig f) {
        int d = only(f.digits);
        int rowEnd = s.figCells[f.cellFirst], inBox = s.figCells[f.cellFirst + 1], boxMate = s.figCells[f.cellFirst + 2], colEnd = s.figCells[f.cellFirst + 3];
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        Vals v = new Vals();
        v.put("d", d).put("a", cellName(rowEnd)).put("b", cellName(colEnd)).put("c", cellName(inBox)).put("e", cellName(boxMate)).put("inUnit", inUnit(18 + BOX[inBox])).put("unit", unitName(18 + BOX[inBox]));
        say(ExplainTexts.X_onlyDigit, v);
        canGo(f.a, d, sorted2(rowEnd, inBox), 0, 2);
        canGo(f.b, d, sorted2(boxMate, colEnd), 0, 2);
        skyLines(s, f, v);
    }

    private void wWing(Sudoku s, Fig f) {
        int p = s.figCells[f.cellFirst], q = s.figCells[f.cellFirst + 1], e1 = s.figCells[f.cellFirst + 2], e2 = s.figCells[f.cellFirst + 3];
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        Vals v = new Vals();
        v.put("a", cellName(p)).put("b", cellName(q)).put("c", cellName(e1)).put("e", cellName(e2)).put("x", onlyText(f.a)).put("y", onlyText(f.digits & ~f.a)).put("inUnit", inUnit(f.b)).put("unit", unitName(f.b));
        say(ExplainTexts.X_ww1, v);
        canGo(f.b, only(f.a), sorted2(e1, e2), 0, 2);
        say(ExplainTexts.X_ww3, v);
        say(ExplainTexts.X_ww4, v);
        say(ExplainTexts.X_ww5, v);
        say(ExplainTexts.X_ww6, v);
        removeFig(s, f);
    }

    private static Fig findFig(Fig[] figs, int n, int kind) {
        for (int i = 0; i < n; i++) if (figs[i].kind == kind) return figs[i];
        return null;
    }

    private void rectangle(Sudoku s, Fig[] figs, int nfig, int t) {
        Fig f = findFig(figs, nfig, Sudoku.FIG_RECTANGLE);
        int[] corners = new int[4];
        for (int i = 0; i < 4; i++) corners[i] = s.figCells[f.cellFirst + i];
        int[] before = cands;
        int m = f.digits;
        keyCells(corners, 0, 4);
        int[] floors = {-1, -1, -1, -1}, roofs = {-1, -1, -1, -1};
        int nfl = 0, nr = 0;
        for (int i = 0; i < 4; i++) {
            if (before[corners[i]] == m) floors[nfl++] = corners[i];
            else roofs[nr++] = corners[i];
        }
        int[] xy = {0, 0};
        int nxy = 0;
        for (int d = 1; d <= 9; d++) if ((m & bit(d)) != 0 && nxy < 2) xy[nxy++] = d;
        Vals v = new Vals();
        v.put("cells", cellList(corners, 0, 4));
        say(ExplainTexts.X_ur1, v);
        v.reset();
        int k = f.b;
        if (t == 25) v.put("cells", cellName(corners[k & 3]));
        else v.put("cells", cellList(floors, 0, nfl));
        if (t == 25) v.put("x", onlyText(f.a)).put("y", onlyText(m & ~f.a));
        else v.put("x", xy[0]).put("y", xy[1]);
        say(ExplainTexts.X_ur2, v);
        v.reset();
        v.put("x", xy[0]).put("y", xy[1]);
        say(ExplainTexts.X_ur3, v);
        Elims el = new Elims();
        for (int i = 0; i < nfig; i++) addFigElims(s, figs[i], el);
        if (t == 10) {
            v.reset();
            v.put("cell", cellName(f.a)).put("x", xy[0]).put("y", xy[1]);
            say(ExplainTexts.X_ur4, v);
        } else if (t == 20 || t == 23) {
            int[] tops = new int[4];
            int nt = 0;
            for (int i = 0; i < 4; i++) if ((f.b & (1 << i)) != 0) tops[nt++] = corners[i];
            v.reset();
            v.put("cells", cellList(tops, 0, nt)).put("z", onlyText(f.a));
            say(ExplainTexts.X_urRoofs, v);
            say(ExplainTexts.X_urSeeAll, v);
        } else if (t == 21) {
            Fig sub = findFig(figs, nfig, Sudoku.FIG_SUBSET);
            int[] tops = new int[4];
            int nt = 0;
            for (int i = 0; i < 4; i++) if ((f.b & (1 << i)) != 0) tops[nt++] = corners[i];
            keyCells(s.figCells, sub.cellFirst, sub.cellCount);
            unitCells(sub.a);
            v.reset();
            v.put("cells", cellList(tops, 0, nt)).put("digits", digitList(f.a));
            say(ExplainTexts.X_urExtra, v);
            v.reset();
            v.put("digits", digitList(f.a)).put("inUnit", inUnit(sub.a)).put("unit", unitName(sub.a)).put("n", sub.cellCount + 1).put("all", digitList(sub.digits)).put("cells", cellList(s.figCells, sub.cellFirst, sub.cellCount));
            say(ExplainTexts.X_urVirtual, v);
            v.reset();
            v.put("inUnit", inUnit(sub.a)).put("unit", unitName(sub.a)).put("digits", digitList(sub.digits));
            say(ExplainTexts.X_naked3, v);
        } else if (t == 22) {
            unitCells(f.b);
            v.reset();
            v.put("inUnit", inUnit(f.b)).put("unit", unitName(f.b)).put("x", onlyText(f.a)).put("y", onlyText(m & ~f.a)).put("a", cellName(roofs[0])).put("b", cellName(roofs[1]));
            say(ExplainTexts.X_ur4a, v);
            say(ExplainTexts.X_ur4b, v);
            say(ExplainTexts.X_ur4c, v);
        } else if (t == 24) {
            v.reset();
            v.put("x", onlyText(f.a)).put("y", onlyText(m & ~f.a)).put("a", cellName(floors[0])).put("b", cellName(floors[1])).put("c", cellName(roofs[0])).put("e", cellName(roofs[1]));
            say(f.b == 0 ? ExplainTexts.X_ur6Rows : ExplainTexts.X_ur6Cols, v);
            say(ExplainTexts.X_ur6b, v);
            say(ExplainTexts.X_ur6c, v);
        } else {
            int a = corners[k & 3], d = corners[(k + 2) & 3];
            int rowMate = -1, colMate = -1;
            for (int i = 0; i < 4; i++) if (rowMate < 0 && corners[i] != d && ROW[corners[i]] == ROW[d]) rowMate = corners[i];
            for (int i = 0; i < 4; i++) if (colMate < 0 && corners[i] != d && COL[corners[i]] == COL[d]) colMate = corners[i];
            v.reset();
            v.put("a", cellName(a)).put("e", cellName(d)).put("b", cellName(rowMate)).put("c", cellName(colMate)).put("x", onlyText(f.a)).put("y", onlyText(m & ~f.a))
                .put("inRow", inUnit(ROW[d])).put("row", unitName(ROW[d])).put("inCol", inUnit(9 + COL[d])).put("col", unitName(9 + COL[d]));
            say(ExplainTexts.X_hr3, v);
            say(ExplainTexts.X_hr4, v);
            say(ExplainTexts.X_hr5, v);
        }
        removeLine(el);
    }

    private void bug(Sudoku s, Fig f) {
        int tri = s.figCells[f.cellFirst];
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        Vals v = new Vals();
        v.put("cell", cellName(tri)).put("digits", digitList(cands[tri])).put("x", onlyText(f.digits));
        say(ExplainTexts.X_bug1, v);
        say(ExplainTexts.X_bug2, v);
        say(ExplainTexts.X_bug3, v);
        say(ExplainTexts.X_bug4, v);
        removeFig(s, f);
    }

    private void emptyRectangle(Sudoku s, Fig f) {
        int d = only(f.digits), near = s.figCells[f.cellFirst], far = s.figCells[f.cellFirst + 1], target = s.figCells[f.cellFirst + 2], box = f.a;
        int row = f.b / 9, col = f.b % 9;
        int[] boxCells = new int[9];
        int nbx = 0;
        for (int k = 0; k < 9; k++) if ((cands[UNITS[box][k]] & bit(d)) != 0) boxCells[nbx++] = UNITS[box][k];
        keyCells(boxCells, 0, nbx);
        int[] pair = {near, far};
        keyCells(pair, 0, 2);
        int[] units = new int[3];
        int nu = sharedUnits(pair, 2, units), link = -1;
        for (int i = 0; i < nu; i++) {
            if (units[i] < 18) {
                link = units[i];
                break;
            }
        }
        int nearLine = link >= 0 && link < 9 ? 9 + COL[near] : ROW[near];
        int crossOff = nearLine < 9 ? row : 9 + col;
        int crossOn = nearLine < 9 ? 9 + col : row;
        Vals v = new Vals();
        v.put("d", d).put("a", cellName(near)).put("b", cellName(far)).put("c", cellName(target)).put("inLine", inUnit(crossOff)).put("line", unitName(crossOff))
            .put("inCross", inUnit(crossOn)).put("cross", unitName(crossOn)).put("inRow", inUnit(row)).put("row", unitName(row)).put("inCol", inUnit(9 + col)).put("col", unitName(9 + col));
        say(ExplainTexts.X_onlyDigit, v);
        canGo(box, d, boxCells, 0, nbx);
        say(ExplainTexts.X_er2, v);
        canGo(link, d, sorted2(near, far), 0, 2);
        say(ExplainTexts.X_er4, v);
        say(ExplainTexts.X_er5, v);
        say(ExplainTexts.X_er6, v);
        removeFig(s, f);
    }

    private void remotePair(Sudoku s, Fig f) {
        int[] xy = {0, 0};
        int n = 0;
        for (int d = 1; d <= 9; d++) if ((f.digits & bit(d)) != 0 && n < 2) xy[n++] = d;
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        Vals v = new Vals();
        v.put("x", xy[0]).put("y", xy[1]).put("cells", cellList(s.figCells, f.cellFirst, f.cellCount)).put("a", cellName(s.figCells[f.cellFirst])).put("b", cellName(s.figCells[f.cellFirst + f.cellCount - 1]));
        say(ExplainTexts.X_rp1, v);
        say(ExplainTexts.X_rp2, v);
        say(ExplainTexts.X_rp3, v);
        say(ExplainTexts.X_rp4, v);
        removeFig(s, f);
    }

    private void quad(Sudoku s, Fig f) {
        keyCells(s.figCells, f.cellFirst, f.cellCount);
        Vals v = new Vals();
        v.put("cells", cellList(s.figCells, f.cellFirst, f.cellCount)).put("digits", digitList(f.a)).put("others", digitList(f.a & ~f.digits)).put("z", onlyText(f.digits));
        say(ExplainTexts.X_q1, v);
        say(ExplainTexts.X_seesNote, null);
        say(ExplainTexts.X_q2, v);
        say(ExplainTexts.X_q3, v);
        say(ExplainTexts.X_q4, v);
        removeFig(s, f);
    }

    private static Node nodeInfo(Sudoku s, int node) {
        Node info = new Node();
        if (node < 729) {
            info.cells[0] = node / 9;
            info.count = 1;
            info.d = node % 9 + 1;
            return info;
        }
        int g = node - 729;
        info.count = s.groupSize[g];
        for (int i = 0; i < info.count && i < 3; i++) info.cells[i] = s.groupCells[g * 3 + i];
        info.d = s.groupDigit[g];
        return info;
    }

    private static String nodeName(Node info) {
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < info.count; i++) {
            if (i > 0) b.append("/");
            b.append(cellName(info.cells[i]));
        }
        return b.toString();
    }

    private static boolean nodeHas(Node info, int c) {
        for (int i = 0; i < info.count; i++) if (info.cells[i] == c) return true;
        return false;
    }

    private String linkText(Sudoku s, int from, int to, int[] before) {
        Node a = nodeInfo(s, from >> 1), b = nodeInfo(s, to >> 1);
        boolean same = a.count == 1 && b.count == 1 && a.cells[0] == b.cells[0];
        int[] cells = new int[6];
        int n = 0;
        for (int i = 0; i < a.count; i++) cells[n++] = a.cells[i];
        for (int i = 0; i < b.count; i++) cells[n++] = b.cells[i];
        int[] units = new int[3];
        int nu = sharedUnits(cells, n, units);
        Vals v = new Vals();
        if ((to & 1) != 0) {
            if (same) {
                v.put("a", nodeName(a)).put("d", a.d).put("e", b.d);
                return sayText(ExplainTexts.X_factOnCell, v);
            }
            int unit = -1;
            for (int i = 0; i < nu && unit < 0; i++) {
                boolean all = true;
                for (int k = 0; k < 9; k++) {
                    int c = UNITS[units[i]][k];
                    if ((before[c] & bit(a.d)) != 0 && !nodeHas(a, c) && !nodeHas(b, c)) all = false;
                }
                if (all) unit = units[i];
            }
            if (unit < 0) unit = nu > 0 ? units[0] : -1;
            v.put("a", nodeName(a)).put("b", nodeName(b)).put("d", b.d).put("inUnit", inUnit(unit)).put("unit", unitName(unit));
            return sayText(ExplainTexts.X_factOnUnit, v);
        }
        if (same) {
            v.put("a", nodeName(a)).put("d", a.d).put("e", b.d);
            return sayText(ExplainTexts.X_factOffCell, v);
        }
        int unit = nu > 0 ? units[0] : -1;
        v.put("a", nodeName(a)).put("b", nodeName(b)).put("d", b.d).put("inUnit", inUnit(unit)).put("unit", unitName(unit));
        return sayText(ExplainTexts.X_factOffSees, v);
    }

    private void linkLine(Sudoku s, int from, int to, int[] before) {
        lines.add(ARROW + linkText(s, from, to, before));
    }

    private void chain(Sudoku s, Fig f) {
        int n = f.cellCount;
        int[] before = cands;
        boolean grouped = false;
        for (int i = 0; i < n; i++) {
            Node info = nodeInfo(s, s.figCells[f.cellFirst + i] >> 1);
            if (info.count > 1) grouped = true;
            keyCells(info.cells, 0, info.count);
        }
        if (grouped) say(ExplainTexts.X_groupNote, null);
        Node first = nodeInfo(s, s.figCells[f.cellFirst] >> 1), last = nodeInfo(s, s.figCells[f.cellFirst + n - 1] >> 1);
        say(ExplainTexts.X_chain0, null);
        Vals v = new Vals();
        v.put("a", nodeName(first)).put("d", first.d);
        say(ExplainTexts.X_chainStart, v);
        for (int i = 1; i < n; i++) linkLine(s, s.figCells[f.cellFirst + i - 1], s.figCells[f.cellFirst + i], before);
        v.reset();
        v.put("a", nodeName(first)).put("d", first.d).put("b", nodeName(last)).put("e", last.d);
        if (f.a != 0) {
            say(ExplainTexts.X_loop1, v);
            say(ExplainTexts.X_loop2, null);
        } else {
            say(ExplainTexts.X_chainEnd, v);
            boolean same = first.count == 1 && last.count == 1 && first.cells[0] == last.cells[0];
            if (first.d == last.d) say(ExplainTexts.X_chainSame, v);
            else if (same) say(ExplainTexts.X_chainCell, v);
            else say(ExplainTexts.X_chainCross, v);
        }
        removeFig(s, f);
    }

    private void alsLine(Sudoku s, Fig f, String name) {
        Vals v = new Vals();
        v.put("name", name).put("cells", cellList(s.figCells, f.cellFirst, f.cellCount)).put("n", f.cellCount).put("digits", digitList(f.digits));
        say(f.cellCount == 1 ? ExplainTexts.X_alsGroupOne : ExplainTexts.X_alsGroup, v);
    }

    private static String groupName(int i) {
        return i >= 0 && i < 26 ? GROUP_NAMES.substring(i, i + 1) : "undefined";
    }

    private static Fig[] byRole(Fig[] list, int n) {
        Fig[] out = new Fig[n];
        System.arraycopy(list, 0, out, 0, n);
        for (int i = 1; i < n; i++) {
            Fig g = out[i];
            int j = i - 1;
            while (j >= 0 && out[j].a > g.a) {
                out[j + 1] = out[j];
                j--;
            }
            out[j + 1] = g;
        }
        return out;
    }

    private void als(Sudoku s, Fig[] figs, int nfig, int t) {
        Fig[] groups = new Fig[nfig];
        int ng = 0;
        for (int i = 0; i < nfig; i++) if (figs[i].kind == Sudoku.FIG_ALS) groups[ng++] = figs[i];
        Elims el = new Elims();
        for (int i = 0; i < nfig; i++) addFigElims(s, figs[i], el);
        for (int i = 0; i < ng; i++) keyCells(s.figCells, groups[i].cellFirst, groups[i].cellCount);
        Vals v = new Vals();
        if (t == 33) {
            Fig link = findFig(figs, nfig, Sudoku.FIG_LINKS);
            Fig a = groups[0], b = groups[1];
            alsLine(s, a, "A");
            alsLine(s, b, "B");
            say(ExplainTexts.X_alsKey, null);
            if (popcount(link.digits) == 1) {
                v.put("x", onlyText(link.digits)).put("a", "A").put("b", "B");
                say(ExplainTexts.X_xz1, v);
                v.reset();
                v.put("x", onlyText(link.digits)).put("z", digitList(a.digits & b.digits & ~link.digits));
                say(ExplainTexts.X_xz2, v);
                say(ExplainTexts.X_xz3, v);
            } else {
                v.put("digits", digitList(link.digits));
                say(ExplainTexts.X_xzDouble, v);
            }
        } else if (t == 34) {
            Fig link = findFig(figs, nfig, Sudoku.FIG_LINKS);
            Fig c = groups[0], a = groups[1], b = groups[2];
            alsLine(s, c, "C");
            alsLine(s, a, "A");
            alsLine(s, b, "B");
            say(ExplainTexts.X_alsKey, null);
            v.put("x", onlyText(link.digits)).put("y", onlyText(link.a)).put("z", digitList(a.digits & b.digits & ~link.digits & ~link.a));
            say(ExplainTexts.X_xy1, v);
            say(ExplainTexts.X_xy2, v);
            say(ExplainTexts.X_xy3, v);
        } else if (t == 35) {
            Fig stem = findFig(figs, nfig, Sudoku.FIG_STEM);
            int cell = s.figCells[stem.cellFirst];
            int[] stemDigits = new int[9];
            int ns = 0;
            for (int d = 1; d <= 9; d++) if ((cands[cell] & bit(d)) != 0) stemDigits[ns++] = d;
            keyCell(cell);
            v.put("cell", cellName(cell)).put("digits", digitList(cands[cell]));
            say(ExplainTexts.X_db1, v);
            say(ExplainTexts.X_alsKey, null);
            Fig[] petals = byRole(groups, ng);
            for (int i = 0; i < ng; i++) {
                Fig g = petals[i];
                v.reset();
                v.put("cell", cellName(cell));
                if (g.a >= 0 && g.a < ns) v.put("d", stemDigits[g.a]);
                else v.put("d", "undefined");
                v.put("name", groupName(i)).put("cells", cellList(s.figCells, g.cellFirst, g.cellCount)).put("z", onlyText(stem.digits));
                say(ExplainTexts.X_db2, v);
            }
            v.reset();
            v.put("cell", cellName(cell)).put("z", onlyText(stem.digits));
            say(ExplainTexts.X_db3, v);
        } else {
            Fig[] ordered = byRole(groups, ng);
            for (int i = 0; i < ng; i++) alsLine(s, ordered[i], groupName(i));
            say(ExplainTexts.X_alsKey, null);
            for (int i = 1; i < ng; i++) {
                v.reset();
                v.put("a", groupName(i - 1)).put("b", groupName(i)).put("x", onlyText(ordered[i].b));
                say(ExplainTexts.X_acLink, v);
            }
            int z = 0;
            for (int i = 0; i < el.count; i++) z |= el.mask[i];
            v.reset();
            v.put("a", groupName(0)).put("b", groupName(ng - 1)).put("z", digitList(z));
            say(ExplainTexts.X_acEnd, v);
        }
        removeLine(el);
    }

    private void sueDeCoq(Sudoku s, Fig[] figs, int nfig) {
        Fig line = findFig(figs, nfig, Sudoku.FIG_LINE), box = findFig(figs, nfig, Sudoku.FIG_BOX);
        int[] cells = s.figCells;
        int ni = line.b;
        int lineFirst = line.cellFirst + line.b, nl = line.cellCount - line.b;
        int boxFirst = box.cellFirst + box.b, nbx = box.cellCount - box.b;
        keyCells(cells, line.cellFirst, line.cellCount);
        keyCells(cells, boxFirst, nbx);
        int interDigits = 0, lineMask = 0, boxMask = 0;
        for (int i = 0; i < ni; i++) interDigits |= cands[cells[line.cellFirst + i]];
        for (int i = 0; i < nl; i++) lineMask |= cands[cells[lineFirst + i]];
        for (int i = 0; i < nbx; i++) boxMask |= cands[cells[boxFirst + i]];
        Vals v = new Vals();
        v.put("cells", cellList(cells, line.cellFirst, ni)).put("inLine", inUnit(line.a)).put("line", unitName(line.a)).put("inBox", inUnit(box.a)).put("box", unitName(box.a))
            .put("digits", digitList(interDigits)).put("lineCells", cellList(cells, lineFirst, nl)).put("lineDigits", digitList(lineMask)).put("boxCells", cellList(cells, boxFirst, nbx))
            .put("boxDigits", digitList(boxMask)).put("lineKeep", digitList(line.digits)).put("boxKeep", digitList(box.digits));
        say(ExplainTexts.X_sdc1, v);
        say(ExplainTexts.X_sdc2, v);
        say(ExplainTexts.X_sdc3, v);
        say(ExplainTexts.X_sdc4, v);
        Elims el = new Elims();
        addFigElims(s, line, el);
        addFigElims(s, box, el);
        removeLine(el);
    }

    private Sudoku scratchFor(Ctx ctx) {
        if (scratch == null) scratch = new Sudoku();
        System.arraycopy(ctx.values, 0, scratch.lv, 0, 81);
        System.arraycopy(ctx.cands, 0, scratch.lc, 0, 81);
        return scratch;
    }

    private static boolean reached(Sudoku s, int st) {
        return s.mark[st] == s.markValue;
    }

    private final int[] need = new int[Sudoku.STATES];
    private final int[] order = new int[Sudoku.STATES];
    private final boolean[] inNeed = new boolean[Sudoku.STATES];
    private final boolean[] inOrder = new boolean[Sudoku.STATES];
    private final int[] path = new int[Sudoku.STATES];

    private int narrate(Sudoku s, int[] targets, int nt, int[] before, boolean write) {
        int nn = 0, no = 0;
        java.util.Arrays.fill(inNeed, false);
        java.util.Arrays.fill(inOrder, false);
        for (int i = 0; i < nt; i++) {
            int np = 0;
            for (int p = targets[i]; p >= 0 && np < Sudoku.STATES; p = s.parent[p]) path[np++] = p;
            for (int j = np - 1; j >= 0; j--) {
                if (inNeed[path[j]]) continue;
                inNeed[path[j]] = true;
                need[nn++] = path[j];
            }
        }
        for (int k = 0; k < Sudoku.STATES && no < nn; k++) {
            int st = s.queue[k];
            if (st >= 0 && st < Sudoku.STATES && inNeed[st] && !inOrder[st]) {
                inOrder[st] = true;
                order[no++] = st;
            }
        }
        for (int i = 0; i < nn; i++) {
            if (inOrder[need[i]]) continue;
            inOrder[need[i]] = true;
            order[no++] = need[i];
        }
        int count = 0;
        for (int i = 0; i < no; i++) {
            int st = order[i];
            if (s.parent[st] < 0) continue;
            count++;
            if (write) linkLine(s, s.parent[st], st, before);
        }
        return count;
    }

    private void staticConflict(Sudoku s, int[] before) {
        Vals v = new Vals();
        int[] targets = new int[729];
        int nt = 0;
        if (s.conflictState >= 0) {
            int st = s.conflictState;
            int other = st ^ 1;
            Node info = nodeInfo(s, st >> 1);
            narrate(s, new int[] {other}, 1, before, true);
            linkLine(s, s.parent[st], st, before);
            v.put("a", nodeName(info)).put("d", info.d);
            say(ExplainTexts.X_conflictBoth, v);
        } else if (s.conflictCell >= 0) {
            int q = s.conflictCell;
            for (int d = 1; d <= 9; d++) {
                int st = (q * 9 + d - 1) * 2;
                if ((before[q] & bit(d)) != 0 && reached(s, st)) targets[nt++] = st;
            }
            narrate(s, targets, nt, before, true);
            v.put("cell", cellName(q));
            say(ExplainTexts.X_conflictCell, v);
        } else if (s.conflictUnit >= 0) {
            int u = s.conflictUnit;
            for (int d = 1; d <= 9; d++) {
                if ((s.conflictDigits & bit(d)) == 0) continue;
                for (int k = 0; k < 9; k++) {
                    int c = UNITS[u][k];
                    int st = (c * 9 + d - 1) * 2;
                    if ((before[c] & bit(d)) != 0 && reached(s, st)) targets[nt++] = st;
                }
            }
            narrate(s, targets, nt, before, true);
            v.put("inUnit", inUnit(u)).put("unit", unitName(u)).put("digits", digitList(s.conflictDigits));
            say(ExplainTexts.X_conflictUnit, v);
        }
    }

    private int staticEnd(Sudoku s, int q, int x, int[] before, boolean write) {
        int off = (q * 9 + x - 1) * 2;
        if (reached(s, off)) return narrate(s, new int[] {off}, 1, before, write);
        for (int f = 1; f <= 9; f++) {
            if ((before[q] & bit(f)) == 0) continue;
            int on = (q * 9 + f - 1) * 2 + 1;
            if (f != x && reached(s, on)) {
                int count = narrate(s, new int[] {on}, 1, before, write);
                if (write) sayArrow(ExplainTexts.X_factOffCell, new Vals().put("a", cellName(q)).put("d", f).put("e", x));
                return count + 1;
            }
        }
        return 0;
    }

    private void cellDigit(int key, int c, int d) {
        say(key, new Vals().put("cell", cellName(c)).put("d", d));
    }

    private void cellE(int key, int c, int x, boolean arrow) {
        Vals v = new Vals().put("cell", cellName(c)).put("e", x);
        if (arrow) sayArrow(key, v);
        else say(key, v);
    }

    private void forcingStatic(Ctx ctx, int t) {
        Sudoku s = scratchFor(ctx);
        int[] before = ctx.cands;
        s.prepareUnits();
        s.groupCount = 0;
        s.buildLinks(30);
        Elims el = new Elims();
        stepElims(ctx, el);
        if (t == 37) {
            for (int i = 0; i < el.count; i++) {
                int c = el.cell[i];
                for (int d = 1; d <= 9; d++) {
                    if ((el.mask[i] & bit(d)) == 0) continue;
                    if (s.reachConsistent(c * 9 + d - 1)) continue;
                    keyCell(c);
                    cellDigit(ExplainTexts.X_tryOn, c, d);
                    staticConflict(s, before);
                    cellDigit(ExplainTexts.X_soNot, c, d);
                }
            }
            removeLine(el);
            return;
        }
        int q = el.cell[0], x = only(el.mask[0]);
        int[] branchCell = new int[81], branchDigit = new int[81];
        int nb = 0;
        Vals v = new Vals();
        if (t == 38) {
            for (int c = 0; c < 81 && nb == 0; c++) {
                if (popcount(before[c]) < 2) continue;
                boolean all = true;
                for (int d = 1; d <= 9 && all; d++) {
                    if ((before[c] & bit(d)) == 0) continue;
                    if (!(!s.reachConsistent(c * 9 + d - 1) || staticEnd(s, q, x, before, false) != 0)) all = false;
                }
                if (all) {
                    for (int d = 1; d <= 9; d++) {
                        if ((before[c] & bit(d)) == 0) continue;
                        branchCell[nb] = c;
                        branchDigit[nb++] = d;
                    }
                    v.reset();
                    v.put("cell", cellName(c)).put("digits", digitList(before[c]));
                    say(ExplainTexts.X_branchCell, v);
                }
            }
        } else {
            for (int u = 0; u < 27 && nb == 0; u++) {
                for (int d = 1; d <= 9 && nb == 0; d++) {
                    int[] cells = new int[9];
                    int n = 0;
                    for (int k = 0; k < 9; k++) if ((before[UNITS[u][k]] & bit(d)) != 0) cells[n++] = UNITS[u][k];
                    if (n < 2) continue;
                    boolean all = true;
                    for (int i = 0; i < n && all; i++) {
                        if (!(!s.reachConsistent(cells[i] * 9 + d - 1) || staticEnd(s, q, x, before, false) != 0)) all = false;
                    }
                    if (all) {
                        for (int i = 0; i < n; i++) {
                            branchCell[nb] = cells[i];
                            branchDigit[nb++] = d;
                        }
                        v.reset();
                        v.put("inUnit", inUnit(u)).put("unit", unitName(u)).put("d", d).put("cells", cellList(cells, 0, n));
                        say(ExplainTexts.X_branchUnit, v);
                    }
                }
            }
        }
        for (int i = 0; i < nb; i++) {
            int c = branchCell[i], d = branchDigit[i];
            keyCell(c);
            if (!s.reachConsistent(c * 9 + d - 1)) {
                cellDigit(ExplainTexts.X_branchIf, c, d);
                staticConflict(s, before);
                continue;
            }
            cellDigit(ExplainTexts.X_branchIf, c, d);
            staticEnd(s, q, x, before, true);
        }
        cellE(ExplainTexts.X_branchEnd, q, x, false);
        removeLine(el);
    }

    private void logLines(Sudoku s, int from) {
        for (int k = from; k < s.logCount; k++) {
            int c = s.logCell[k], d = s.logDigit[k], why = s.logWhy[k];
            if (why == -2) continue;
            Vals v = new Vals().put("cell", cellName(c)).put("d", d);
            if (why == -1) sayArrow(ExplainTexts.X_netNaked, v);
            else if (why == -3) sayArrow(ExplainTexts.X_netNested, v);
            else sayArrow(ExplainTexts.X_netHidden, v.put("inUnit", inUnit(why)).put("unit", unitName(why)));
        }
    }

    private void netConflict(Sudoku s) {
        if (s.conflictCell >= 0) sayArrow(ExplainTexts.X_conflictCell, new Vals().put("cell", cellName(s.conflictCell)));
        else if (s.conflictCell == -2) sayArrow(ExplainTexts.X_conflictTwice, new Vals().put("inUnit", inUnit(s.conflictUnit)).put("unit", unitName(s.conflictUnit)).put("digits", digitList(s.conflictDigits)));
        else if (s.conflictUnit >= 0) sayArrow(ExplainTexts.X_conflictUnit, new Vals().put("inUnit", inUnit(s.conflictUnit)).put("unit", unitName(s.conflictUnit)).put("digits", digitList(s.conflictDigits)));
        else sayArrow(ExplainTexts.X_conflictAny, null);
    }

    private static boolean tryNet(Sudoku s, int level, int c, int d) {
        s.logging = true;
        s.logLevel = level;
        s.logCount = 0;
        s.conflictCell = -1;
        s.conflictUnit = -1;
        boolean ok = s.branch(level, -1, c, d);
        s.logging = false;
        return ok;
    }

    private static boolean netTarget(Sudoku s, int level, int q, int x) {
        int at = level * 81;
        return s.sv[at + q] != 0 ? s.sv[at + q] != x : (s.sc[at + q] & bit(x)) == 0;
    }

    private boolean contradiction(Sudoku s, int level, int c, int d) {
        if (tryNet(s, level, c, d)) return false;
        keyCell(c);
        cellDigit(ExplainTexts.X_tryOn, c, d);
        logLines(s, 0);
        netConflict(s);
        cellDigit(ExplainTexts.X_soNot, c, d);
        return true;
    }

    private static boolean fits(Sudoku s, int[] cells, int[] digits, int n, int q, int x) {
        for (int i = 0; i < n; i++) {
            if (!tryNet(s, 0, cells[i], digits[i])) continue;
            if (!netTarget(s, 0, q, x)) return false;
        }
        return true;
    }

    private void forcingNet(Ctx ctx, int t) {
        Sudoku s = scratchFor(ctx);
        int[] before = ctx.cands;
        Elims el = new Elims();
        stepElims(ctx, el);
        int level = 0;
        if (t == 41) {
            level = ctx.rating - Sudoku.TECH_BASE[41] + 1;
            if (level < 1) level = 1;
        }
        boolean done = false;
        for (int i = 0; i < el.count; i++) {
            for (int d = 1; d <= 9; d++) {
                if ((el.mask[i] & bit(d)) == 0) continue;
                if (contradiction(s, level, el.cell[i], d)) done = true;
            }
        }
        if (!done) {
            int q = el.cell[0], x = only(el.mask[0]);
            int[] cells = new int[81], digits = new int[81];
            int nb = 0;
            boolean found = false;
            for (int c = 0; c < 81 && !found; c++) {
                int n = 0;
                for (int d = 1; d <= 9; d++) {
                    if ((before[c] & bit(d)) == 0) continue;
                    cells[n] = c;
                    digits[n++] = d;
                }
                if (n >= 2 && fits(s, cells, digits, n, q, x)) {
                    found = true;
                    nb = n;
                    say(ExplainTexts.X_branchCell, new Vals().put("cell", cellName(c)).put("digits", digitList(before[c])));
                }
            }
            for (int u = 0; u < 27 && !found; u++) {
                for (int d = 1; d <= 9 && !found; d++) {
                    int n = 0;
                    for (int k = 0; k < 9; k++) {
                        int c = UNITS[u][k];
                        if ((before[c] & bit(d)) == 0) continue;
                        cells[n] = c;
                        digits[n++] = d;
                    }
                    if (n >= 2 && fits(s, cells, digits, n, q, x)) {
                        found = true;
                        nb = n;
                        say(ExplainTexts.X_branchUnit, new Vals().put("inUnit", inUnit(u)).put("unit", unitName(u)).put("d", d).put("cells", cellList(cells, 0, n)));
                    }
                }
            }
            for (int i = 0; i < nb; i++) {
                int c = cells[i], d = digits[i];
                keyCell(c);
                if (!tryNet(s, 0, c, d)) {
                    cellDigit(ExplainTexts.X_branchIf, c, d);
                    logLines(s, 0);
                    netConflict(s);
                    continue;
                }
                cellDigit(ExplainTexts.X_branchIf, c, d);
                logLines(s, 0);
                cellE(ExplainTexts.X_netOut, q, x, true);
            }
            cellE(ExplainTexts.X_branchEnd, q, x, false);
        }
        removeLine(el);
    }

    private void part(int start) {
        if (lines.size() > start) lines.add("");
    }

    private final Fig[] figs = new Fig[Sudoku.FIG_MAX];

    private boolean eliminationStep(Ctx ctx) {
        int t = ctx.t;
        Sudoku s = ctx.engine;
        int nfig = figuresOf(s, figs);
        int start = lines.size();
        if (t >= 37 && t <= 39) {
            forcingStatic(ctx, t);
            return true;
        }
        if (t == 40 || t == 41) {
            forcingNet(ctx, t);
            return true;
        }
        if (nfig == 0) return false;
        if (t == 1 || t == 2 || t == 11 || t == 12) {
            for (int i = 0; i < nfig; i++) {
                part(start);
                if (figs[i].kind == Sudoku.FIG_POINTING || figs[i].kind == Sudoku.FIG_CLAIMING) locked(s, figs[i]);
                else subset(s, figs[i]);
            }
        } else if (t == 3 || t == 5 || t == 13 || (t >= 14 && t <= 16) || t >= 42) fish(s, figs[0]);
        else if (t == 4 || t == 6) wing(s, figs[0], t);
        else if (t == 7) skyscraper(s, figs[0]);
        else if (t == 8) kite(s, figs[0]);
        else if (t == 9) wWing(s, figs[0]);
        else if (t == 10 || (t >= 20 && t <= 25)) rectangle(s, figs, nfig, t);
        else if (t == 17) emptyRectangle(s, figs[0]);
        else if (t == 18) remotePair(s, figs[0]);
        else if (t == 19) quad(s, figs[0]);
        else if (t == 26) bug(s, figs[0]);
        else if (t >= 27 && t <= 31) chain(s, figs[0]);
        else if (t == 32) sueDeCoq(s, figs, nfig);
        else if (t >= 33 && t <= 36) als(s, figs, nfig, t);
        return lines.size() > start;
    }

    private boolean explainStep(Ctx ctx, Section section) {
        key = section.key;
        area = section.area;
        cands = ctx.cands;
        int start = lines.size();
        boolean ok = true;
        if (ctx.t == 0) {
            if (ctx.unit == 3) nakedSingle(ctx);
            else hiddenSingle(ctx);
        } else {
            ok = eliminationStep(ctx);
        }
        if (!ok) {
            while (lines.size() > start) lines.remove(lines.size() - 1);
            return false;
        }
        section.first = start;
        section.count = lines.size() - start;
        return true;
    }

    private void clear() {
        lines.clear();
        sections.clear();
    }

    int hint(int[] values, int[] givens) {
        clear();
        if (x[0] == null) return 0;
        if (engine == null) engine = new Sudoku();
        Sudoku s = engine;
        s.tracing = true;
        s.load(values);
        java.util.Arrays.fill(removedAt, 0);
        int[] elimCell = new int[729], elimDigit = new int[729];
        int steps = 0;
        boolean single = false;
        while (!s.complete() && !s.stuck()) {
            int[] before = s.lc.clone();
            int t = s.step();
            if (t < 0) break;
            if (t == 0) {
                single = values[s.stepCell] == 0;
                break;
            }
            int n = 0;
            Section section = new Section();
            sections.add(section);
            section.tech = t;
            System.arraycopy(before, 0, section.cands, 0, 81);
            for (int c = 0; c < 81; c++) {
                if (s.lv[c] != 0) continue;
                section.elim[c] = before[c] & ~s.lc[c];
                for (int d = 1; d <= 9; d++) {
                    if ((section.elim[c] & bit(d)) == 0) continue;
                    elimCell[n] = c;
                    elimDigit[n++] = d;
                }
            }
            steps++;
            Ctx ctx = new Ctx();
            ctx.t = t;
            ctx.engine = s;
            ctx.unit = s.stepUnit;
            ctx.cell = -1;
            ctx.values = values;
            ctx.cands = before;
            ctx.elimCell = elimCell;
            ctx.elimDigit = elimDigit;
            ctx.elimCount = n;
            ctx.removedAt = removedAt;
            ctx.rating = s.stepRating;
            if (!explainStep(ctx, section)) {
                s.tracing = false;
                clear();
                return 0;
            }
            for (int i = 0; i < n; i++) if (removedAt[elimCell[i] * 9 + elimDigit[i] - 1] == 0) removedAt[elimCell[i] * 9 + elimDigit[i] - 1] = steps;
        }
        s.tracing = false;
        if (!single || !s.hint(values, givens)) {
            clear();
            return 0;
        }
        Section section = new Section();
        sections.add(section);
        section.tech = 0;
        section.unit = s.stepUnit;
        section.cell = s.stepCell;
        section.digit = s.stepDigit;
        System.arraycopy(s.hintBefore, 0, section.cands, 0, 81);
        System.arraycopy(s.hintCross, 0, section.elim, 0, 81);
        Ctx ctx = new Ctx();
        ctx.t = 0;
        ctx.engine = s;
        ctx.unit = s.stepUnit;
        ctx.cell = s.stepCell;
        ctx.d = s.stepDigit;
        ctx.values = values;
        ctx.cands = section.cands;
        ctx.elimCell = elimCell;
        ctx.elimDigit = elimDigit;
        ctx.removedAt = removedAt;
        if (!explainStep(ctx, section)) {
            clear();
            return 0;
        }
        return sections.size();
    }

    boolean language(String code) {
        int found = -1;
        for (int pass = 0; pass < 2 && found < 0; pass++) {
            String want = pass == 0 ? code : "en";
            for (int i = 0; i < ExplainTexts.CODES.length; i++) {
                if (ExplainTexts.CODES[i].equals(want)) {
                    found = i;
                    break;
                }
            }
        }
        if (found < 0) return false;
        String[] rows = ExplainTexts.PACKS[found].split("\n", -1);
        if (rows.length < ExplainTexts.KEYS) return false;
        System.arraycopy(rows, 0, x, 0, ExplainTexts.KEYS);
        capFrom.clear();
        capTo.clear();
        String[] caps = x[ExplainTexts.X_caps].split("\u001f", -1);
        for (int i = 0; i + 1 < caps.length; i += 2) {
            if (caps[i].length() != 1) continue;
            capFrom.add(caps[i].charAt(0));
            capTo.add(caps[i + 1]);
        }
        return true;
    }
}
