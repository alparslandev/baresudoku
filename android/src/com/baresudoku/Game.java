package com.baresudoku;

import java.util.ArrayList;
import java.util.Arrays;

final class Game {
    static final int NONE = -1;
    static final int COLORS = 6;
    static final int MISTAKE_LIMIT = 3;
    final int[] given = new int[81];
    final int[] solution = new int[81];
    final int[] value = new int[81];
    final int[] notes = new int[81];
    final int[] corner = new int[81];
    final int[] color = new int[81];
    final ArrayList<int[]> history = new ArrayList<int[]>();
    final ArrayList<int[]> future = new ArrayList<int[]>();
    private final int[] record = new int[328];
    private int recordLength;
    boolean active;
    boolean solved;
    boolean noteMode;
    boolean cornerMode;
    boolean showErrors = true;
    boolean limited;
    boolean assisted;
    int mistakes;
    int slips;
    int level;
    int rating;
    int selected = NONE;
    int sticky;
    int recent = NONE;
    int brush = NONE;
    long elapsed;
    long runningSince;
    int size = 81;
    int n = 9;
    int all = Sudoku.ALL;
    int[][] peers = Sudoku.PEERS;

    void setShape(Variant.Shape shape) {
        size = shape == null ? 81 : shape.size;
        n = shape == null ? 9 : shape.n;
        all = shape == null ? Sudoku.ALL : shape.all;
        peers = Sudoku.PEERS;
        if (shape == null) return;
        peers = new int[shape.size][];
        for (int c = 0; c < shape.size; c++) peers[c] = Arrays.copyOfRange(shape.peerCells, c * Variant.MAX_PEERS, c * Variant.MAX_PEERS + shape.peerCount[c]);
    }

    int candidatesOf(int cell) {
        int used = 0;
        for (int p : peers[cell]) if (value[p] != 0) used |= Sudoku.bit(value[p]);
        return all & ~used;
    }

    boolean sees(int a, int b) {
        for (int p : peers[a]) if (p == b) return true;
        return false;
    }

    void start(int[] puzzle, int[] full, int newLevel) {
        Arrays.fill(given, 0);
        Arrays.fill(solution, 0);
        System.arraycopy(puzzle, 0, given, 0, size);
        System.arraycopy(full, 0, solution, 0, size);
        level = newLevel;
        rating = 0;
        assisted = false;
        active = true;
        restart();
    }

    void restart() {
        System.arraycopy(given, 0, value, 0, 81);
        Arrays.fill(notes, 0);
        Arrays.fill(corner, 0);
        Arrays.fill(color, 0);
        history.clear();
        future.clear();
        recordLength = 0;
        solved = false;
        mistakes = 0;
        slips = 0;
        noteMode = false;
        cornerMode = false;
        selected = NONE;
        sticky = 0;
        recent = NONE;
        brush = NONE;
        elapsed = 0;
        running = false;
        hintKind = HINT_NONE;
    }

    boolean lost() {
        return limited && mistakes >= MISTAKE_LIMIT;
    }

    boolean over() {
        return solved || lost();
    }

    boolean canEdit() {
        return active && !over() && selected >= 0 && given[selected] == 0 && !settled(selected);
    }

    void select(int cell) {
        if (sticky == 0 && brush == NONE) selected = cell;
    }

    boolean enter(int d) {
        if (!canEdit()) return false;
        int c = selected;
        if (noteMode) {
            if (value[c] != 0) return false;
            touch(c);
            if (cornerMode) corner[c] ^= Sudoku.bit(d);
            else notes[c] ^= Sudoku.bit(d);
            return commit();
        }
        touch(c);
        int was = value[c];
        if (was != 0) lift(c);
        if (was == d) return commit();
        value[c] = d;
        if (d != solution[c]) {
            slips++;
            if (limited) mistakes++;
        }
        notes[c] = 0;
        corner[c] = 0;
        int b = Sudoku.bit(d);
        for (int p : peers[c]) {
            if (((notes[p] | corner[p]) & b) != 0) {
                touch(p);
                notes[p] &= ~b;
                corner[p] &= ~b;
            }
        }
        commit();
        checkSolved();
        if (lost()) selected = NONE;
        if (sticky != 0 && (over() || remaining(sticky) <= 0)) sticky = 0;
        return true;
    }

    boolean key(int d) {
        if (d < 1 || d > n) return false;
        if (sticky != 0) {
            sticky = sticky == d || remaining(d) <= 0 ? 0 : d;
            return false;
        }
        if (selected != NONE) {
            if (canEdit() && (noteMode ? value[selected] == 0 : value[selected] != d)) return enter(d);
            if (!active || over() || (value[selected] != d && !settled(selected))) return false;
            selected = NONE;
        }
        sticky = remaining(d) <= 0 ? 0 : d;
        return false;
    }

    boolean tap(int cell) {
        if (!active || over()) return false;
        if (brush != NONE) {
            color[cell] = color[cell] == brush ? 0 : brush;
            future.clear();
            return true;
        }
        if (sticky == 0) {
            selected = cell == selected ? NONE : cell;
            return false;
        }
        int v = value[cell];
        if (v != 0 && (noteMode || !wrong(cell))) {
            if (remaining(v) > 0) sticky = v;
            return false;
        }
        selected = cell;
        boolean changed = enter(sticky);
        selected = NONE;
        recent = cell;
        return changed;
    }

    boolean erase() {
        if (selected == NONE && sticky != 0 && recent != NONE) {
            selected = recent;
            boolean changed = erase();
            selected = NONE;
            return changed;
        }
        if (selected == NONE && sticky == 0) return clearNotes();
        if (!canEdit() || (value[selected] == 0 && notes[selected] == 0 && corner[selected] == 0)) return false;
        touch(selected);
        if (value[selected] != 0) lift(selected);
        else {
            notes[selected] = 0;
            corner[selected] = 0;
        }
        return commit();
    }

    void cycleNotes() {
        if (!noteMode) noteMode = true;
        else if (!cornerMode) cornerMode = true;
        else {
            noteMode = false;
            cornerMode = false;
        }
    }

    boolean paint(int k) {
        if (!active || over()) return false;
        if (selected < 0) {
            brush = brush == k ? NONE : k;
            return false;
        }
        color[selected] = color[selected] == k ? 0 : k;
        future.clear();
        return true;
    }

    private int[] entryOf(int cell, boolean fromEmpty) {
        for (int k = history.size() - 1; k >= 0; k--) {
            int[] r = history.get(k);
            if (r[0] == cell && !(fromEmpty && r[1] != 0)) return r;
        }
        return null;
    }

    private void lift(int c) {
        int b = Sudoku.bit(value[c]);
        int[] r = entryOf(c, false);
        value[c] = 0;
        for (int i = 4; r != null && i < r.length; i += 4) {
            int p = r[i];
            int back = r[i + 2] & b & ~notes[p];
            int backCorner = r[i + 3] & b & ~corner[p];
            if ((back | backCorner) == 0 || value[p] != 0 || (candidatesOf(p) & b) == 0) continue;
            touch(p);
            notes[p] |= back;
            corner[p] |= backCorner;
        }
        int[] own = entryOf(c, true);
        if (own != null) {
            int open = candidatesOf(c);
            notes[c] = own[2] & open;
            corner[c] = own[3] & open;
        }
    }

    private void touch(int cell) {
        for (int i = 0; i < recordLength; i += 4) if (record[i] == cell) return;
        record[recordLength++] = cell;
        record[recordLength++] = value[cell];
        record[recordLength++] = notes[cell];
        record[recordLength++] = corner[cell];
    }

    private boolean commit() {
        if (recordLength == 0) return false;
        history.add(Arrays.copyOf(record, recordLength));
        recordLength = 0;
        future.clear();
        return true;
    }

    private void checkSolved() {
        for (int i = 0; i < size; i++) if (value[i] != solution[i]) return;
        solved = true;
        selected = NONE;
    }

    boolean conflict(int cell) {
        int v = value[cell];
        if (v == 0) return false;
        for (int p : peers[cell]) if (value[p] == v) return true;
        return false;
    }

    boolean settled(int cell) {
        return (showErrors || limited) && given[cell] == 0 && value[cell] != 0 && value[cell] == solution[cell];
    }

    boolean wrong(int cell) {
        return (showErrors || limited) && given[cell] == 0 && value[cell] != 0 && value[cell] != solution[cell];
    }

    int remaining(int d) {
        int left = n;
        for (int i = 0; i < size; i++) if (value[i] == d) left--;
        return left;
    }

    void resume(long now) {
        if (active && !over() && !running) {
            running = true;
            runningSince = now;
        }
    }

    void pause(long now) {
        if (running) {
            elapsed += now - runningSince;
            running = false;
        }
    }

    long time(long now) {
        return elapsed + (running ? now - runningSince : 0);
    }

    private int[] snapshot(int[] r) {
        int[] out = new int[r.length];
        for (int i = 0; i < r.length; i += 4) {
            out[i] = r[i];
            out[i + 1] = value[r[i]];
            out[i + 2] = notes[r[i]];
            out[i + 3] = corner[r[i]];
        }
        return out;
    }

    private void apply(int[] r) {
        for (int i = 0; i < r.length; i += 4) {
            value[r[i]] = r[i + 1];
            notes[r[i]] = r[i + 2];
            corner[r[i]] = r[i + 3];
        }
    }

    boolean undo() {
        if (!active || over() || history.isEmpty()) return false;
        int[] r = history.remove(history.size() - 1);
        future.add(snapshot(r));
        apply(r);
        if (isSweep(r)) {
            noteMode = hidesNotes(r);
            cornerMode = false;
        }
        if (sticky == 0 && brush == NONE) selected = r[0];
        return true;
    }

    boolean canRedo() {
        return active && !over() && !future.isEmpty();
    }

    boolean redo() {
        if (!canRedo()) return false;
        int[] r = future.remove(future.size() - 1);
        history.add(snapshot(r));
        apply(r);
        if (isSweep(r)) {
            noteMode = hidesNotes(r);
            cornerMode = false;
        }
        if (sticky == 0 && brush == NONE) selected = r[0];
        checkSolved();
        if (sticky != 0 && (over() || remaining(sticky) <= 0)) sticky = 0;
        return true;
    }

    boolean finishable() {
        if (!active || over() || n < 4) return false;
        int empty = 0;
        for (int i = 0; i < size; i++) {
            if (value[i] != 0) {
                if (value[i] != solution[i]) return false;
                continue;
            }
            if (candidatesOf(i) != Sudoku.bit(solution[i])) return false;
            empty++;
        }
        return empty > 0;
    }

    boolean finish() {
        if (!finishable()) return false;
        for (int i = 0; i < size; i++) {
            if (value[i] != 0) continue;
            touch(i);
            value[i] = solution[i];
            notes[i] = 0;
            corner[i] = 0;
        }
        commit();
        sticky = 0;
        brush = NONE;
        hintKind = HINT_NONE;
        checkSolved();
        return true;
    }

    private static boolean isSweep(int[] r) {
        return r.length >= 8 && r[0] == r[r.length - 4];
    }

    private static boolean hidesNotes(int[] r) {
        for (int i = 0; i < r.length; i += 4) if (r[i + 2] == 0) return false;
        return true;
    }

    private int[] lastSweep() {
        for (int k = history.size() - 1; k >= 0; k--) if (isSweep(history.get(k))) return history.get(k);
        return null;
    }

    private boolean commitSweep() {
        if (recordLength == 0) return false;
        for (int i = 0; i < 4; i++) record[recordLength++] = record[i];
        return commit();
    }

    private boolean lacksNotes() {
        for (int i = 0; i < size; i++) if (value[i] == 0 && notes[i] == 0 && candidatesOf(i) != 0) return true;
        return false;
    }

    private void showNotes() {
        int[] sweep = lastSweep();
        boolean hidden = sweep != null && hidesNotes(sweep);
        int[] kept = new int[81];
        for (int i = 0; hidden && i < sweep.length; i += 4) kept[sweep[i]] = sweep[i + 2];
        for (int i = 0; i < size; i++) {
            if (value[i] != 0) continue;
            int open = candidatesOf(i);
            int m = sweep == null ? open : hidden ? (notes[i] | kept[i]) & open : notes[i];
            if (m == 0) m = open;
            if (notes[i] == m) continue;
            touch(i);
            notes[i] = m;
        }
    }

    private void hideNotes() {
        for (int i = 0; i < size; i++) {
            if (value[i] != 0 || notes[i] == 0) continue;
            touch(i);
            notes[i] = 0;
        }
    }

    boolean clearNotes() {
        if (!active || over()) return false;
        for (int i = 0; i < 81; i++) {
            if (value[i] != 0 || (notes[i] == 0 && corner[i] == 0)) continue;
            touch(i);
            notes[i] = 0;
            corner[i] = 0;
        }
        return commitSweep();
    }

    boolean fillNotes() {
        if (!active || over()) return false;
        boolean show = lacksNotes();
        if (show) showNotes();
        else hideNotes();
        if (!commitSweep()) return false;
        noteMode = show;
        cornerMode = false;
        return true;
    }

    static final int HINT_NONE = 0;
    static final int HINT_WRONG = 1;
    static final int HINT_PLACE = 2;
    int hintKind;
    int hintCell = NONE;
    int hintDigit;
    int hintTech;
    int hintUnit;
    final int[] hintCross = new int[81];
    private int hintMoves;

    boolean hintActive() {
        return hintKind != HINT_NONE && active && !over() && history.size() == hintMoves && selected == hintCell;
    }

    boolean hint(Sudoku engine) {
        boolean done = hintStep(engine, null);
        if (done) assisted = true;
        return done;
    }

    boolean hint(Variant engine) {
        boolean done = hintStep(null, engine);
        if (done) assisted = true;
        return done;
    }

    private boolean hintStep(Sudoku engine, Variant variant) {
        if (!active || over()) return false;
        sticky = 0;
        brush = NONE;
        if (hintActive() && hintKind == HINT_PLACE && value[hintCell] == 0) {
            noteMode = false;
            cornerMode = false;
            hintKind = HINT_NONE;
            return enter(hintDigit);
        }
        hintKind = HINT_NONE;
        for (int i = 0; i < size; i++) {
            if (given[i] == 0 && value[i] != 0 && value[i] != solution[i]) {
                hintKind = HINT_WRONG;
                hintCell = i;
                selected = i;
                hintMoves = history.size();
                return true;
            }
        }
        if (variant != null) {
            if (!variant.hint(value, given)) return false;
            Arrays.fill(hintCross, 0);
            hintCell = variant.stepCell;
            hintDigit = variant.stepDigit;
            hintTech = variant.hintTech;
            hintUnit = variant.stepUnit;
        } else {
            if (!engine.hint(value, given)) return false;
            System.arraycopy(engine.hintCross, 0, hintCross, 0, 81);
            hintCell = engine.stepCell;
            hintDigit = engine.stepDigit;
            hintTech = engine.hintTech;
            hintUnit = engine.stepUnit;
        }
        hintKind = HINT_PLACE;
        selected = hintCell;
        hintMoves = history.size();
        return true;
    }

    String encode(long now) {
        StringBuilder sb = new StringBuilder(700);
        sb.append(active ? 1 : 0).append('|').append(level).append('|').append(solved ? 1 : 0).append('|')
            .append(showErrors ? 1 : 0).append('|').append(noteMode ? 1 : 0).append('|').append(selected).append('|')
            .append(time(now)).append('|');
        appendDigits(sb, given, size);
        sb.append('|');
        appendDigits(sb, solution, size);
        sb.append('|');
        appendDigits(sb, value, size);
        sb.append('|');
        appendMasks(sb, notes, size);
        sb.append('|').append(history.size());
        for (int[] r : history) {
            sb.append('|');
            for (int i = 0; i < r.length; i++) {
                if (i > 0) sb.append(',');
                sb.append(r[i]);
            }
        }
        sb.append('|');
        appendMasks(sb, corner, size);
        sb.append('|');
        appendDigits(sb, color, size);
        sb.append('|').append(cornerMode ? 1 : 0);
        sb.append('|').append(limited ? 1 : 0).append('|').append(mistakes);
        sb.append('|').append(assisted ? 1 : 0);
        sb.append('|').append(slips);
        return sb.toString();
    }

    private static void appendMasks(StringBuilder sb, int[] masks, int size) {
        for (int i = 0; i < size; i++) {
            int m = masks[i];
            sb.append((char) ('0' + (m >> 6))).append((char) ('0' + ((m >> 3) & 7))).append((char) ('0' + (m & 7)));
        }
    }

    private boolean readMasks(String s, int[] masks) {
        if (s.length() != size * 3) return false;
        Arrays.fill(masks, 0);
        for (int i = 0; i < size; i++) {
            int m = 0;
            for (int k = 0; k < 3; k++) {
                int o = s.charAt(i * 3 + k) - '0';
                if (o < 0 || o > 7) return false;
                m = (m << 3) | o;
            }
            masks[i] = m & all;
        }
        return true;
    }

    private static void appendDigits(StringBuilder sb, int[] a, int size) {
        for (int i = 0; i < size; i++) sb.append((char) ('0' + a[i]));
    }

    private void readDigits(String s, int[] a) {
        if (s.length() != size) throw new IllegalArgumentException();
        Arrays.fill(a, 0);
        for (int i = 0; i < size; i++) {
            int v = s.charAt(i) - '0';
            if (v < 0 || v > 9) throw new IllegalArgumentException();
            a[i] = v;
        }
    }

    boolean decode(String s) {
        active = false;
        if (s == null) return false;
        try {
            String[] f = s.split("\\|", -1);
            if (f.length < 12) return false;
            int stated = stated(f[11]);
            boolean counted = stated >= 0 && f.length == 19 + stated;
            boolean tagged = counted || stated >= 0 && f.length == 18 + stated;
            showErrors = f[3].equals("1");
            limited = f.length >= 17 && f[f.length - (counted ? 4 : tagged ? 3 : 2)].equals("1");
            if (!f[0].equals("1")) return true;
            int lvl = Integer.parseInt(f[1]);
            int sel = Integer.parseInt(f[5]);
            long time = Long.parseLong(f[6]);
            if (lvl < 0 || lvl >= Sudoku.LEVELS || sel < NONE || sel >= size || time < 0) return false;
            readDigits(f[7], given);
            readDigits(f[8], solution);
            readDigits(f[9], value);
            if (!readMasks(f[10], notes)) return false;
            int n = Integer.parseInt(f[11]);
            boolean lives = n >= 0 && (f.length == 17 + n || tagged);
            boolean extended = n >= 0 && (f.length == 15 + n || lives);
            if (n < 0 || (!extended && f.length != 12 + n)) return false;
            int width = extended ? 4 : 3;
            history.clear();
            future.clear();
            for (int k = 0; k < n; k++) {
                String[] parts = f[12 + k].split(",");
                if (parts.length % width != 0) return false;
                int[] r = new int[parts.length / width * 4];
                for (int i = 0, j = 0; i < parts.length; i += width, j += 4) {
                    r[j] = Integer.parseInt(parts[i]);
                    r[j + 1] = Integer.parseInt(parts[i + 1]);
                    r[j + 2] = Integer.parseInt(parts[i + 2]);
                    r[j + 3] = extended ? Integer.parseInt(parts[i + 3]) : 0;
                }
                history.add(r);
            }
            Arrays.fill(corner, 0);
            Arrays.fill(color, 0);
            cornerMode = false;
            if (extended) {
                if (!readMasks(f[12 + n], corner)) return false;
                readDigits(f[13 + n], color);
                for (int i = 0; i < size; i++) if (color[i] > COLORS) return false;
                cornerMode = f[14 + n].equals("1");
            }
            int lapses = lives ? Integer.parseInt(f[16 + n]) : 0;
            if (lapses < 0) return false;
            int slipped = counted ? Integer.parseInt(f[18 + n]) : lapses;
            if (slipped < 0) return false;
            recordLength = 0;
            level = lvl;
            rating = 0;
            solved = f[2].equals("1");
            mistakes = lapses;
            slips = slipped;
            assisted = tagged && f[17 + n].equals("1");
            noteMode = f[4].equals("1");
            cornerMode = noteMode && cornerMode;
            selected = sel;
            sticky = 0;
            brush = NONE;
            elapsed = time;
            running = false;
            hintKind = HINT_NONE;
            active = true;
            return true;
        } catch (RuntimeException e) {
            active = false;
            return false;
        }
    }

    private static int stated(String s) {
        try {
            return Integer.parseInt(s);
        } catch (NumberFormatException e) {
            return -1;
        }
    }

    static boolean half(String s, int level, Variant.Shape shape) {
        if (s == null || s.isEmpty()) return false;
        Game probe = new Game();
        probe.setShape(shape);
        return probe.decode(s) && probe.active && !probe.over() && probe.level == level;
    }

    boolean loadHalf(String s, int level, Variant.Shape shape) {
        if (!half(s, level, shape)) return false;
        setShape(shape);
        boolean errors = showErrors, limit = limited;
        boolean ok = decode(s);
        showErrors = errors;
        limited = limit;
        return ok;
    }

    boolean running;
}
