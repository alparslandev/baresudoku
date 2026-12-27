package com.baresudoku;

import java.io.BufferedReader;
import java.io.FileReader;
import java.io.PrintStream;
import java.io.FileOutputStream;
import java.io.FileDescriptor;
import java.io.BufferedOutputStream;

public final class ExplainTrace {
    private static int[] parse(String text, int from) {
        int[] out = new int[81];
        for (int i = 0; i < 81; i++) out[i] = text.charAt(from + i) - '0';
        return out;
    }

    public static void main(String[] args) throws Exception {
        PrintStream out = new PrintStream(new BufferedOutputStream(new FileOutputStream(FileDescriptor.out), 1 << 16), false, "UTF-8");
        String off = args.length > 1 ? args[1] : "";
        String langs = args.length > 2 ? args[2] : "en,tr";
        for (String lang : langs.split(",")) {
            Explain e = new Explain();
            e.language(lang);
            e.engine = new Sudoku();
            for (String id : off.split(",")) if (!id.isEmpty()) e.engine.techOff[Integer.parseInt(id)] = true;
            int index = 0;
            try (BufferedReader r = new BufferedReader(new FileReader(args[0]))) {
                for (String line; (line = r.readLine()) != null; ) {
                    if (line.length() < 163) continue;
                    int n = e.hint(parse(line, 0), parse(line, 82));
                    out.print("P " + lang + " " + index++ + " " + n + "\n");
                    for (int i = 0; i < n; i++) {
                        Explain.Section s = e.sections.get(i);
                        out.print("S " + s.tech + " " + s.unit + " " + s.cell + " " + s.digit + "\n");
                        for (int k = 0; k < s.count; k++) out.print("L " + e.lines.get(s.first + k) + "\n");
                        StringBuilder b = new StringBuilder("K ");
                        boolean first = true;
                        for (int c = 0; c < 81; c++) if (s.key[c]) { b.append(first ? "" : ",").append(c); first = false; }
                        b.append("\nU ");
                        first = true;
                        for (int c = 0; c < 81; c++) if (s.area[c]) { b.append(first ? "" : ",").append(c); first = false; }
                        b.append("\nE ");
                        first = true;
                        for (int c = 0; c < 81; c++) if (s.elim[c] != 0) { b.append(first ? "" : ",").append(c).append(':').append(s.elim[c]); first = false; }
                        b.append("\nC ");
                        for (int c = 0; c < 81; c++) b.append(c > 0 ? "," : "").append(s.cands[c]);
                        out.print(b.append("\n"));
                    }
                }
            }
        }
        out.flush();
    }
}
