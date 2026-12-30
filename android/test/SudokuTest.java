package com.baresudoku;

import java.util.Arrays;
import java.util.Locale;

final class SudokuTest {
    static int failures;
    static final String[] LEVEL_NAMES = {"Kolay", "Orta", "Zor", "Uzman", "Usta"};

    public static void main(String[] args) {
        int n = args.length > 0 ? Integer.parseInt(args[0]) : 100;
        Sudoku engine = new Sudoku(20260929);
        registryTests();
        seedTests();
        languageTests();
        sharedPuzzleTests();
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            long start = System.nanoTime();
            int clues = 0;
            int[] techniques = new int[Sudoku.TECH_COUNT];
            for (int i = 0; i < n; i++) {
                int[] puzzle = engine.generate(level);
                int[] solution = engine.solution;
                check(engine.countSolutions(puzzle, 2) == 1, "tek cozum yok");
                check(Arrays.equals(engine.found, solution), "cozum tam izgarayla eslesmiyor");
                int r = verifiedRate(engine, puzzle, solution);
                check(engine.rate(puzzle) == r, "derece tekrarinda farkli");
                int order = engine.rateOrder;
                boolean levelOk = level < 2 ? r == Sudoku.TECH_BASE[0] : level == 2 ? order >= 1 && order <= 2
                    : level == 3 ? order >= 3 && r < Sudoku.MASTER_RATING : r >= Sudoku.MASTER_RATING && engine.rateHard >= Sudoku.MASTER_STEPS;
                check(levelOk, LEVEL_NAMES[level] + " icin derece " + r + " sira " + order);
                techniques[engine.rateTech]++;
                clues += count(puzzle);
                hintWalk(engine, puzzle, solution);
            }
            long ms = (System.nanoTime() - start) / 1000000;
            System.out.printf("%-6s %4d bulmaca, ort ipucu %.1f, %5.1f ms/bulmaca, teknik dagilimi %s%n",
                LEVEL_NAMES[level], n, clues / (double) n, ms / (double) n, Arrays.toString(techniques));
        }
        gameTests(engine);
        mistakeTests(engine);
        halfTests(engine);
        eraseTests(engine);
        stickyTests(engine);
        cornerTests(engine);
        finishTests(engine);
        redoTests(engine);
        assistTests(engine);
        explainTests();
        variantTests();
        variantHalfTests();
        System.out.println(failures == 0 ? "TAMAM" : "HATA: " + failures);
        if (failures != 0) System.exit(1);
    }

    static void halfTests(Sudoku e) {
        int[] puzzle = e.generate(2);
        Game g = new Game();
        g.start(puzzle, e.solution, 2);
        g.showErrors = false;
        g.limited = true;
        int cell = firstEmpty(puzzle);
        g.select(cell);
        check(g.enter(e.solution[cell]), "yarim oyuna rakam girilmedi");
        g.elapsed = 5000;
        String half = g.encode(0);
        check(Game.half(half, 2, null) && !Game.half(half, 1, null) && !Game.half(null, 2, null) && !Game.half("", 2, null) && !Game.half("bozuk", 2, null), "yarim oyun tanimi yanlis");
        Game h = new Game();
        h.showErrors = true;
        h.limited = false;
        check(h.loadHalf(half, 2, null) && h.active && h.level == 2 && h.value[cell] == e.solution[cell] && h.elapsed == 5000, "yarim oyun yuklenmedi");
        check(h.showErrors && !h.limited, "yarim oyun ayarlari ezdi");
        int[] before = h.value.clone();
        check(!h.loadHalf(half, 3, null) && !h.loadHalf("bozuk", 2, null) && h.active && Arrays.equals(before, h.value), "gecersiz yarim oyun mevcut oyunu bozdu");
        for (int i = 0; i < 81; i++) {
            if (g.value[i] != 0) continue;
            g.select(i);
            g.enter(e.solution[i]);
        }
        check(g.solved && !Game.half(g.encode(0), 2, null), "cozulen oyun yarim sayildi");
        Game lost = new Game();
        lost.start(puzzle, e.solution, 2);
        lost.limited = true;
        for (int k = 0; k < Game.MISTAKE_LIMIT; k++) {
            int c = firstEmpty(lost.value);
            lost.select(c);
            lost.enter(e.solution[c] == 9 ? 1 : e.solution[c] + 1);
            if (!lost.lost()) lost.erase();
        }
        check(lost.lost() && !Game.half(lost.encode(0), 2, null), "kaybedilen oyun yarim sayildi");
        check(!Game.half(new Game().encode(0), 0, null), "oyunsuz kayit yarim sayildi");
    }

    static int verifiedRate(Sudoku e, int[] puzzle, int[] solution) {
        e.load(puzzle);
        int max = 0;
        while (!e.complete()) {
            check(!e.stuck(), "cikmaz sokak");
            int t = e.step();
            check(t >= 0, "mantikla cozulemedi");
            if (t < 0) return -1;
            check(e.stepRating >= Sudoku.TECH_BASE[t], "adim derecesi taban altinda");
            if (e.stepRating > max) max = e.stepRating;
            for (int i = 0; i < 81; i++) {
                if (e.valueAt(i) != 0) check(e.valueAt(i) == solution[i], "yanlis yerlestirme, teknik " + t);
                else check((e.candidatesAt(i) & Sudoku.bit(solution[i])) != 0, "dogru rakam elendi, teknik " + t);
            }
        }
        return max;
    }

    static void hintWalk(Sudoku e, int[] puzzle, int[] solution) {
        int[] values = puzzle.clone();
        int steps = 0;
        while (count(values) < 81) {
            check(e.hint(values, puzzle), "ipucu bulunamadi");
            if (values[e.stepCell] != 0) {
                check(false, "ipucu dolu hucreye geldi");
                return;
            }
            check(solution[e.stepCell] == e.stepDigit, "ipucu rakami yanlis");
            check(e.hintTech >= 0 && e.hintTech < Sudoku.TECH_COUNT, "ipucu teknigi aralik disi");
            crossCheck(e, values, solution);
            values[e.stepCell] = e.stepDigit;
            if (++steps > 81) {
                check(false, "ipucu yuruyusu bitmedi");
                return;
            }
        }
    }

    static boolean sameUnit(int unit, int a, int b) {
        return unit == 0 ? Sudoku.ROW[a] == Sudoku.ROW[b] : unit == 1 ? Sudoku.COL[a] == Sudoku.COL[b] : Sudoku.BOX[a] == Sudoku.BOX[b];
    }

    static void crossCheck(Sudoku e, int[] values, int[] solution) {
        int c = e.stepCell;
        int b = 1 << (e.stepDigit - 1);
        boolean any = false;
        for (int j = 0; j < 81; j++) {
            if (e.hintCross[j] == 0) continue;
            any = true;
            check(values[j] == 0, "ipucu dolu kareyi ciziyor");
            check((e.hintCross[j] & (1 << (solution[j] - 1))) == 0, "ipucu dogru rakami ciziyor");
            check((e.hintCross[j] & ~Sudoku.candidates(values, j)) == 0, "ipucu zaten olmayan adayi ciziyor");
        }
        check(any == (e.hintTech > 0), "cizik ve teknik uyusmuyor");
        if (e.stepUnit <= 2) {
            for (int j = 0; j < 81; j++) {
                if (j == c || values[j] != 0 || !sameUnit(e.stepUnit, c, j) || (Sudoku.candidates(values, j) & b) == 0) continue;
                check((e.hintCross[j] & b) != 0, "birimde cizilmemis baska yer kaldi");
            }
        } else {
            check((Sudoku.candidates(values, c) & ~e.hintCross[c]) == b, "karede cizilmemis baska aday kaldi");
        }
    }

    static String digits(int[] puzzle) {
        StringBuilder b = new StringBuilder();
        for (int v : puzzle) b.append(v);
        return b.toString();
    }

    static void seedTests() {
        Sudoku a = new Sudoku();
        a.seed(162088025);
        check(digits(a.generate(1)).equals("000020006000004700680100009004070068003000900250040100300002087007400000100030000") && a.rating == 10, "tohumlu uretim (Orta) beklenen bulmaca degil");
        a.seed(162088027);
        check(digits(a.generate(3)).equals("300600480000320600091000002000060007009705800500040000900000310003096000018004006") && a.rating == 40, "tohumlu uretim (Uzman) beklenen bulmaca degil");
        System.out.println("Tohumlu uretim testleri gecti");
    }

    static void registryTests() {
        boolean[] seen = new boolean[Sudoku.TECH_COUNT];
        for (int k = 0; k < Sudoku.TECH_COUNT; k++) {
            int id = Sudoku.TECH_ORDER[k];
            check(!seen[id], "teknik sirasinda tekrar");
            seen[id] = true;
            if (k < 3) check(id == k, "ilk uc teknik yerinde degil");
            if (k > 3) {
                int prev = Sudoku.TECH_ORDER[k - 1];
                check(Sudoku.TECH_BASE[prev] < Sudoku.TECH_BASE[id] || (Sudoku.TECH_BASE[prev] == Sudoku.TECH_BASE[id] && prev < id), "teknik sirasi dereceye gore degil");
            }
            check((Sudoku.TECH_BASE[id] < Sudoku.MASTER_RATING) == (k < Sudoku.EXPERT_LIMIT), "uzman siniri yanlis");
        }
        check(LEVEL_NAMES.length >= Sudoku.LEVELS, "seviye adi eksik");
    }

    static int count(int[] values) {
        int n = 0;
        for (int v : values) if (v != 0) n++;
        return n;
    }

    static void languageTests() {
        check(Texts.CODES.length == Texts.PACKS.length, "dil kodu ve metin paketi sayisi farkli");
        for (int i = 0; i < Texts.PACKS.length; i++) {
            String[] parts = Texts.PACKS[i].split("\n", -1);
            check(parts.length == Texts.KEYS, Texts.CODES[i] + " paketinde " + parts.length + " metin");
            for (String part : parts) check(!part.isEmpty(), Texts.CODES[i] + " paketinde bos metin");
        }
        String[][] cases = {{"tr-TR", "tr"}, {"de-AT", "de"}, {"pt-BR", "pt"}, {"zh-CN", "zh-Hans"}, {"zh-Hans-SG", "zh-Hans"}, {"zh-TW", "zh-Hant"},
            {"zh-HK", "zh-Hant"}, {"zh-Hant-CN", "zh-Hant"}, {"iw-IL", "he"}, {"he-IL", "he"}, {"in-ID", "id"}, {"id-ID", "id"}, {"fil-PH", "tl"},
            {"tl-PH", "tl"}, {"nb-NO", "nb"}, {"no-NO", "nb"}, {"nn-NO", "nb"}, {"az-Arab-IR", "azb"}, {"az-AZ", "az"}, {"sr-Latn-RS", "sr"},
            {"uz-Cyrl-UZ", "uz"}, {"ja-JP", "ja"}, {"ar-EG", "ar"}};
        for (String[] pair : cases) {
            Locale locale = Locale.forLanguageTag(pair[0]);
            check(Lang.code(locale).equals(pair[1]), pair[0] + " icin dil kodu " + Lang.code(locale));
            check(Lang.index(locale) >= 0, pair[0] + " icin metin paketi yok");
        }
        check(Lang.index(Locale.forLanguageTag("en-GB")) == -2, "Ingilizce temel tabloda kalmali");
        check(Lang.index(Locale.forLanguageTag("eo")) == -1, "bilinmeyen dil sonraki tercihe gecmeli");
    }

    static boolean unitsOk(Variant v, int[] grid) {
        Variant.Shape s = v.shape;
        for (int u = 0; u < s.unitCount; u++) {
            int m = 0;
            for (int k = 0; k < s.n; k++) m |= 1 << (grid[s.unitCells[u * 9 + k]] - 1);
            if (m != s.all) return false;
        }
        for (int k = 0; k < s.cageCount; k++) {
            int m = 0, sum = 0;
            for (int i = 0; i < s.cageSize[k]; i++) {
                int d = grid[s.cageCells[k * 9 + i]];
                if ((m & (1 << (d - 1))) != 0) return false;
                m |= 1 << (d - 1);
                sum += d;
            }
            if (sum != s.cageSum[k]) return false;
        }
        return true;
    }

    static void variantHalfTests() {
        for (int kind = 0; kind < Variant.KINDS; kind++) {
            Variant v = new Variant(kind, 91);
            int[] puzzle = v.generate(1);
            Game g = new Game();
            g.setShape(v.shape);
            g.start(puzzle, v.solution, 1);
            int cell = firstEmpty(puzzle);
            g.select(cell);
            check(g.enter(v.solution[cell]), "varyant yarim oyuna rakam girilmedi");
            String half = g.encode(0);
            check(Game.half(half, 1, v.shape) && !Game.half(half, 2, v.shape), "varyant yarim oyun tanimi yanlis");
            Game h = new Game();
            check(!h.loadHalf("bozuk", 1, v.shape) && h.size == 81, "bozuk varyant kaydi sekli degistirdi");
            check(h.loadHalf(half, 1, v.shape) && h.size == v.shape.size && h.value[cell] == v.solution[cell] && h.history.size() == 1, "varyant yarim oyun yuklenmedi");
            check(Arrays.equals(Arrays.copyOf(h.given, h.size), puzzle), "varyant yarim oyun verilenleri degisti");
        }
    }

    static void variantTests() {
        for (int kind = 0; kind < Variant.KINDS; kind++) {
            for (int level = 0; level < Variant.LEVELS; level++) {
                Variant v = new Variant(kind, 1000 + level);
                int[] puzzle = v.generate(level);
                int size = v.shape.size;
                int[] solution = Arrays.copyOf(v.solution, size);
                check(puzzle.length == size, "varyant bulmaca boyu");
                check(v.countSolutions(puzzle, 2) == 1, "varyant tek cozumlu degil");
                check(Arrays.equals(Arrays.copyOf(v.found, size), solution), "varyant cozumu tam izgarayla eslesmiyor");
                check(unitsOk(v, solution), "varyant cozumu birim ya da kafes kuralini bozuyor");
                for (int c = 0; c < size; c++) if (puzzle[c] != 0) check(puzzle[c] == solution[c], "varyant verileni cozumle uyusmuyor");
                check(Arrays.equals(new Variant(kind, 1000 + level).generate(level), puzzle), "ayni tohum farkli varyant bulmacasi");
            }
            Variant v = new Variant(kind, 77);
            int[] puzzle = v.generate(1);
            int size = v.shape.size;
            int[] solution = Arrays.copyOf(v.solution, size);
            Game g = new Game();
            g.setShape(v.shape);
            g.start(puzzle, solution, 1);
            int ones = 0;
            for (int d : puzzle) if (d == 1) ones++;
            check(g.remaining(1) == v.shape.n - ones, "varyant kalan sayisi");
            int cell = 0;
            while (puzzle[cell] != 0) cell++;
            int peer = -1;
            for (int p : g.peers[cell]) if (peer < 0 && puzzle[p] != 0) peer = p;
            g.select(cell);
            check(g.enter(puzzle[peer]) && g.conflict(cell), "varyant cakismasi eslere gore degil");
            check(g.undo(), "varyant geri alma");
            check(!g.key(v.shape.n + 1), "alan disi rakam kabul edildi");
            check(g.fillNotes(), "varyant notlari doldurulmadi");
            for (int c = 0; c < size; c++) if (g.value[c] == 0) check((g.notes[c] & Sudoku.bit(solution[c])) != 0, "varyant notunda dogru rakam yok");
            for (int steps = 0; !g.solved && steps < 200; steps++) {
                check(g.hint(v), "varyant ipucu bulunamadi");
                check(g.hint(v), "varyant ipucu yerlestirmedi");
            }
            check(g.solved, "varyant ipucu yolu bulmacayi cozmedi");
            String saved = g.encode(0);
            Game h = new Game();
            h.setShape(v.shape);
            check(h.decode(saved) && Arrays.equals(Arrays.copyOf(h.value, size), solution), "varyant kaydi geri yuklenmedi");
            if (size != 81) check(!new Game().decode(saved), "6x6 kaydi klasik oyuna yuklendi");
            check(!Game.half(saved, 1, null) || size == 81, "varyant kaydi klasik yarim oyun sayildi");
            check(h.assisted, "varyant ipucu isareti kayitta yok");
        }
        Variant a = new Variant(Variant.KIND_MINI), b = new Variant(Variant.KIND_MINI);
        check(!Arrays.equals(a.generate(1), b.generate(1)), "tohumsuz iki varyant ayni bulmacayi uretti");
        tinyTests();
    }

    static void tinyTests() {
        check(Variant.freeKind(Variant.KIND_MINI) && Variant.freeKind(Variant.KIND_TINY), "mini varyantlar herkese acik degil");
        check(!Variant.freeKind(Variant.KIND_KILLER) && !Variant.freeKind(Variant.KIND_DIAGONAL), "killer ya da diagonal herkese acildi");
        Variant.Shape s = new Variant(Variant.KIND_TINY, 5).shape;
        check(s.n == 3 && s.size == 9 && s.all == 7 && s.unitCount == 6, "3x3 sekli");
        for (int u = 0; u < s.unitCount; u++) check(s.unitType[u] != Variant.UNIT_BOX, "3x3 seklinde kutu var");
        for (int c = 0; c < s.size; c++) check(s.peerCount[c] == 4, "3x3 esi dort degil");
        for (int level = 0; level < Variant.LEVELS; level++) {
            for (int seed = 1; seed <= 40; seed++) {
                Variant v = new Variant(Variant.KIND_TINY, seed * 31 + level);
                int[] puzzle = v.generate(level);
                int clues = 0;
                for (int d : puzzle) {
                    check(d >= 0 && d <= 3, "3x3 rakami 1-3 disinda");
                    if (d != 0) clues++;
                }
                check(v.countSolutions(puzzle, 2) == 1, "3x3 tek cozumlu degil");
                if (level == 0) check(clues == 6, "3x3 kolayda 6 veri yok");
                if (level == 1) check(clues == 4, "3x3 ortada 4 veri yok");
                if (level == 2) {
                    check(clues >= 2 && clues <= 3, "3x3 zorda veri sayisi");
                    for (int c = 0; c < 9; c++) {
                        if (puzzle[c] == 0) continue;
                        int d = puzzle[c];
                        puzzle[c] = 0;
                        check(v.countSolutions(puzzle, 2) != 1, "3x3 zor bulmaca en kucuk degil");
                        puzzle[c] = d;
                    }
                }
                Game g = new Game();
                g.setShape(v.shape);
                g.start(puzzle, Arrays.copyOf(v.solution, 9), level);
                for (int c = 0; c < 9; c++) {
                    g.select(c);
                    if (g.value[c] == 0) g.enter(v.solution[c]);
                    check(g.solved || !g.finishable(), "3x3 oyunda bitir cikti");
                }
                check(g.solved, "3x3 dogru rakamlarla cozulmedi");
            }
        }
    }

    static int[] digitsOf(String text) {
        int[] out = new int[81];
        for (int i = 0; i < 81; i++) out[i] = text.charAt(i) - '0';
        return out;
    }

    static boolean lineClean(String line) {
        return line.indexOf('{') < 0 && !line.contains("undefined") && !line.contains("NaN");
    }

    static void explainTests() {
        String[][] list = ExplainExamples.LIST;
        Explain en = new Explain();
        check(en.language("en"), "ingilizce aciklama yok");
        int[] counts = new int[list.length];
        int[][] techs = new int[list.length][];
        int seen = 0;
        for (int i = 0; i < list.length; i++) {
            String[] ex = list[i];
            int tech = Integer.parseInt(ex[1]);
            int[] values = digitsOf(ex[2]), given = digitsOf(ex[3]), solution = digitsOf(ex[4]);
            int n = en.hint(values, given);
            counts[i] = n;
            techs[i] = new int[n];
            check(n > 0, ex[0]);
            if (n == 0) continue;
            seen += n;
            boolean found = false, worded = ex[5].isEmpty();
            for (int k = 0; k < n; k++) {
                Explain.Section s = en.sections.get(k);
                techs[i][k] = s.tech;
                check(s.count > 0, "aciklama bolumu bos");
                int keys = 0, crossed = 0;
                for (int c = 0; c < 81; c++) {
                    if (s.key[c]) keys++;
                    if (s.elim[c] != 0) crossed++;
                    check((s.elim[c] & ~(s.tech > 0 ? s.cands[c] : Sudoku.candidates(values, c))) == 0, "aciklama olmayan adayi ciziyor");
                }
                if (s.tech > 0) check(keys > 0 && crossed > 0, "eleme bolumunde anahtar kare ya da cizik yok");
                for (int l = 0; l < s.count; l++) {
                    String line = en.lines.get(s.first + l);
                    check(lineClean(line), "aciklama satirinda bos yer tutucu");
                    if (s.tech == tech && !ex[5].isEmpty() && line.contains(ex[5])) worded = true;
                }
                if (s.tech == tech) found = true;
            }
            check(found, ex[0] + " teknigi aciklamada yok");
            check(worded, ex[0] + " teknik adi aciklamada yok");
            Explain.Section last = en.sections.get(n - 1);
            check(last.tech == 0 && last.cell >= 0 && values[last.cell] == 0, "son bolum yerlestirme degil");
            check(last.cell >= 0 && solution[last.cell] == last.digit, "aciklama yanlis rakam yerlestiriyor");
            Sudoku fresh = new Sudoku();
            check(fresh.hint(values, given), "ipucu bulunamadi");
            check(fresh.stepCell == last.cell && fresh.stepDigit == last.digit, "aciklama ipucuyla ayni kareyi gostermiyor");
            check(Arrays.equals(fresh.hintCross, last.elim), "aciklama ipucuyla ayni cizikleri gostermiyor");
            check(!en.engine.tracing, "aciklama izlemeyi acik birakti");
            check(en.engine.hint(values, given) && en.engine.stepCell == fresh.stepCell && Arrays.equals(fresh.hintCross, en.engine.hintCross), "aciklamadan sonra ipucu degisti");
        }
        for (String code : ExplainTexts.CODES) {
            Explain e = new Explain();
            check(e.language(code), code + " dili acilmadi");
            for (int i = 0; i < list.length; i++) {
                int n = e.hint(digitsOf(list[i][2]), digitsOf(list[i][3]));
                check(n == counts[i], code + " dilinde bolum sayisi farkli");
                for (int k = 0; k < n && k < techs[i].length; k++) check(e.sections.get(k).tech == techs[i][k], code + " dilinde teknik sirasi farkli");
                for (String line : e.lines) check(lineClean(line), code + " dilinde aciklama satirinda bos yer tutucu");
            }
        }
        Explain missing = new Explain();
        int[] firstValues = digitsOf(list[0][2]), firstGiven = digitsOf(list[0][3]);
        check(missing.language("xx") && missing.hint(firstValues, firstGiven) == en.hint(firstValues, firstGiven) && missing.lines.equals(en.lines), "bilinmeyen dil ingilizceye dusmedi");
        System.out.println("Aciklama: " + list.length + " ornek, " + seen + " bolum, " + ExplainTexts.CODES.length + " dil");
    }

    static void check(boolean ok, String what) {
        if (ok) return;
        failures++;
        if (failures <= 20) System.out.println("HATA: " + what);
    }

    static boolean singlesLeft(Game g) {
        int empty = 0;
        for (int i = 0; i < 81; i++) {
            if (g.value[i] != 0) {
                if (g.value[i] != g.solution[i]) return false;
                continue;
            }
            int m = Sudoku.candidates(g.value, i);
            if (m == 0 || (m & (m - 1)) != 0) return false;
            empty++;
        }
        return empty > 0;
    }

    static void finishWalk(Game g) {
        boolean first = true;
        for (int i = 0; i < 81 && !g.solved; i++) {
            if (g.value[i] != 0) continue;
            boolean expected = singlesLeft(g);
            check(g.finishable() == expected, "bitir kosulu tek aday sayimiyla uyusmuyor");
            if (expected) {
                if (first) {
                    int wrong = g.solution[i] == 9 ? 1 : g.solution[i] + 1;
                    g.select(i);
                    check(g.enter(wrong) && !g.finishable(), "yanlis rakam varken bitir cikti");
                    check(g.undo() && g.finishable(), "yanlis geri alininca bitir donmedi");
                    g.select(Game.NONE);
                    first = false;
                }
                int[] before = g.value.clone();
                int count = g.history.size();
                check(g.finish() && g.solved && g.history.size() == count + 1 && Arrays.equals(g.value, g.solution), "bitir cozmedi");
                check(!g.finishable() && !g.finish(), "cozulmus oyunda bitir cikti");
                g.solved = false;
                check(g.undo() && Arrays.equals(g.value, before), "bitir tek geri al ile donmedi");
                check(g.finish() && g.solved, "bitir ikinci kez cozmedi");
                return;
            }
            g.select(i);
            check(g.enter(g.solution[i]), "bitir yuruyusunde rakam girilmedi");
        }
        check(g.solved, "bitir yuruyusu bitmedi");
    }

    static void finishTests(Sudoku e) {
        int[] puzzle = e.generate(1);
        Game g = new Game();
        g.start(puzzle, e.solution, 1);
        check(!g.finishable() && !g.finish(), "yeni oyunda bitir cikti");
        finishWalk(g);
        g.restart();
        g.limited = true;
        int cell = firstEmpty(puzzle);
        int wrong = g.solution[cell] == 9 ? 1 : g.solution[cell] + 1;
        g.select(cell);
        for (int k = 0; k < 3; k++) {
            g.enter(wrong);
            if (g.value[cell] == 0) g.enter(wrong);
        }
        check(g.lost(), "kaybetme kurulamadi");
        for (int i = 0; i < 81; i++) if (i != cell) g.value[i] = g.solution[i];
        check(!g.finishable(), "kaybedilen oyunda bitir cikti");
    }

    static void redoTests(Sudoku e) {
        int[] puzzle = e.generate(1);
        int[] solution = e.solution.clone();
        Game g = new Game();
        g.start(puzzle, solution, 1);
        check(!g.canRedo() && !g.redo(), "yeni oyunda ileri al var");
        int[] cells = new int[3];
        int[][] states = new int[4][];
        states[0] = g.value.clone();
        int k = 0;
        for (int i = 0; i < 81 && k < 3; i++) {
            if (puzzle[i] != 0) continue;
            cells[k] = i;
            g.select(i);
            check(g.enter(solution[i]), "ileri al testi rakam girilmedi");
            k++;
            states[k] = g.value.clone();
        }
        check(!g.canRedo(), "hamleden sonra ileri al var");
        check(g.undo() && g.undo() && Arrays.equals(g.value, states[1]), "iki geri al yanlis");
        check(g.canRedo() && g.future.size() == 2, "geri aldiktan sonra ileri al yok");
        check(g.redo() && Arrays.equals(g.value, states[2]) && g.selected == cells[1], "ileri al ikinci hamleyi donmedi");
        check(g.redo() && Arrays.equals(g.value, states[3]), "ileri al ucuncu hamleyi donmedi");
        check(!g.canRedo() && !g.redo(), "yigin bitince ileri al var");
        check(g.undo() && g.undo() && g.undo() && Arrays.equals(g.value, states[0]), "uc geri al yanlis");
        check(g.redo() && g.redo() && g.redo() && Arrays.equals(g.value, states[3]) && g.history.size() == 3, "uc ileri al yanlis");
        check(g.undo() && g.canRedo(), "geri al ileri al acmadi");
        int other = -1;
        for (int i = 0; i < 81 && other < 0; i++) if (g.value[i] == 0 && i != cells[2]) other = i;
        g.select(other);
        check(g.enter(solution[other]) && !g.canRedo(), "yeni hamle ileri al yiginini silmedi");
        check(g.undo() && g.canRedo(), "geri al ileri al acmadi");
        g.select(other);
        check(g.paint(2) && !g.canRedo(), "boya ileri al yiginini silmedi");
        g.paint(2);
        int[] notesBefore = g.notes.clone();
        check(g.fillNotes() && g.noteMode, "notlar dolmadi");
        int[] filled = g.notes.clone();
        check(g.undo() && Arrays.equals(g.notes, notesBefore), "not doldurma geri alinmadi");
        g.noteMode = false;
        check(g.redo() && Arrays.equals(g.notes, filled) && g.noteMode && !g.cornerMode, "not doldurma ileri alinmadi");
        int[] shown = g.notes.clone();
        check(g.clearNotes() && !g.canRedo(), "notlari temizle yigini silmedi");
        check(g.undo() && Arrays.equals(g.notes, shown) && g.redo(), "notlari temizle ileri alinmadi");
        for (int i = 0; i < 81; i++) if (g.value[i] == 0) check(g.notes[i] == 0, "temizleme ileri alinca not kaldi");
        check(g.undo(), "temizleme geri alinmadi");
        String saved = g.encode(0);
        Game h = new Game();
        check(h.decode(saved) && h.future.isEmpty() && !h.canRedo(), "ileri al kayda girdi");
        check(saved.equals(h.encode(0)), "ileri al kayit bicimini degistirdi");
        check(g.canRedo(), "ileri al kayit sonrasi kayboldu");
        g.restart();
        check(!g.canRedo(), "bastan baslayinca ileri al kaldi");
        int last = -1;
        for (int i = 0; i < 81; i++) if (g.value[i] == 0) last = i;
        for (int i = 0; i < 81; i++) {
            if (g.value[i] != 0 || i == last) continue;
            g.select(i);
            g.enter(solution[i]);
        }
        g.select(last);
        check(g.enter(solution[last]) && g.solved, "son kare cozmedi");
        g.solved = false;
        check(g.undo() && !g.solved && g.redo() && g.solved && !g.canRedo(), "son hamleyi ileri almak cozmedi");
        System.out.println("Bitir ve ileri al testleri gecti");
    }

    static void eraseTests(Sudoku e) {
        int[] puzzle = e.generate(1);
        Game g = new Game();
        g.start(puzzle, e.solution, 1);
        int cell = firstEmpty(puzzle);
        int right = e.solution[cell];
        int peer = -1, guard = -1, far = -1;
        for (int p : Sudoku.PEERS[cell]) if (peer < 0 && puzzle[p] == 0) peer = p;
        for (int p : Sudoku.PEERS[peer]) if (guard < 0 && puzzle[p] == 0 && p != cell) guard = p;
        for (int i = 0; i < 81 && far < 0; i++) if (puzzle[i] == 0 && i != cell && i != peer && i != guard) far = i;
        int wrong = e.solution[peer];
        int other = 1;
        while (other == wrong || other == right) other++;
        int own = Sudoku.candidates(g.value, cell);
        g.noteMode = true;
        g.select(cell);
        for (int d = 1; d <= 9; d++) if ((own & Sudoku.bit(d)) != 0) g.enter(d);
        g.select(peer);
        g.enter(wrong);
        g.noteMode = false;
        check(g.notes[cell] == own && g.notes[peer] == Sudoku.bit(wrong), "sil testi notlari yazilmadi");
        g.select(cell);
        check(g.enter(wrong) && g.notes[cell] == 0 && g.notes[peer] == 0, "yanlis rakam notlari silmedi");
        Game h = new Game();
        check(h.decode(g.encode(0)) && h.erase() && h.notes[cell] == own && h.notes[peer] == Sudoku.bit(wrong), "kayittan sonra sil notlari getirmedi");
        g.select(far);
        check(g.enter(e.solution[far]), "araya hamle girilemedi");
        g.select(cell);
        check(g.erase() && g.value[cell] == 0, "sil rakami silmedi");
        check(g.notes[cell] == (own & Sudoku.candidates(g.value, cell)), "sil karenin kendi notlarini getirmedi");
        check(g.notes[peer] == Sudoku.bit(wrong), "sil esteki notu getirmedi");
        check(g.undo() && g.value[cell] == wrong && g.notes[cell] == 0 && g.notes[peer] == 0, "silmeyi geri al rakami ve silinen notlari donmedi");
        check(g.enter(right) && g.value[cell] == right && g.notes[peer] == Sudoku.bit(wrong), "ustune yazinca eski rakamin notu donmedi");
        check(g.undo() && g.value[cell] == wrong && g.notes[peer] == 0, "ustune yazmayi geri al bozuk");
        check(g.enter(other) && g.erase() && g.value[cell] == 0, "ikinci yanlis silinemedi");
        check(g.notes[cell] == (own & Sudoku.candidates(g.value, cell)) && g.notes[peer] == Sudoku.bit(wrong), "iki yanlistan sonra sil notlari getirmedi");
        check(g.enter(wrong) && g.notes[peer] == 0, "yanlis rakam tekrar girilemedi");
        g.selected = Game.NONE;
        g.key(wrong);
        check(g.sticky == wrong && g.tap(cell) && g.value[cell] == 0 && g.notes[peer] == Sudoku.bit(wrong), "kilitli rakamla silince not donmedi");
        g.key(wrong);
        check(g.sticky == 0 && g.undo() && g.value[cell] == wrong && g.notes[peer] == 0, "kilitli silmeyi geri al bozuk");
        g.select(guard);
        check(g.enter(wrong), "ayni rakam ese girilemedi");
        g.select(cell);
        check(g.erase() && g.value[cell] == 0 && g.notes[peer] == 0, "satirinda duran rakamin notu geri geldi");
    }

    static void mistakeTests(Sudoku e) {
        int[] puzzle = e.generate(1);
        Game g = new Game();
        g.start(puzzle, e.solution, 1);
        g.limited = true;
        g.showErrors = false;
        int cell = firstEmpty(puzzle);
        int right = e.solution[cell];
        int wrong = right == 9 ? 1 : right + 1;
        g.select(cell);
        check(g.enter(wrong) && g.mistakes == 1 && g.wrong(cell) && !g.lost(), "yanlis sayilmadi");
        check(g.enter(wrong) && g.value[cell] == 0 && g.mistakes == 1, "rakami kaldirmak sayaci degistirdi");
        check(g.enter(wrong) && g.mistakes == 2, "ikinci yanlis sayilmadi");
        check(g.undo() && g.value[cell] == 0 && g.mistakes == 2, "geri al sayaci dusurdu");
        String saved = g.encode(0);
        Game h = new Game();
        check(g.slips == 2, "toplam hata sayilmadi");
        check(h.decode(saved) && h.limited && h.mistakes == 2 && h.slips == 2 && saved.equals(h.encode(0)), "hata hakki kaydi gidip gelmedi");
        Game old = new Game();
        String legacy = saved.substring(0, saved.lastIndexOf('|', saved.lastIndexOf('|', saved.lastIndexOf('|', saved.lastIndexOf('|') - 1) - 1) - 1));
        check(old.decode(legacy) && old.active && !old.limited && old.mistakes == 0, "hata hakkisiz eski kayit okunmadi");
        g.select(cell);
        check(g.enter(right) && g.mistakes == 2, "dogru rakam sayildi");
        int other = Game.NONE;
        for (int i = cell + 1; i < 81 && other < 0; i++) if (g.value[i] == 0) other = i;
        int miss = e.solution[other] == 9 ? 1 : e.solution[other] + 1;
        g.select(other);
        check(g.enter(miss) && g.mistakes == 3 && g.lost() && g.over() && !g.solved && g.selected == Game.NONE, "ucuncu yanlista oyun bitmedi");
        g.select(other);
        check(!g.enter(right) && !g.erase() && !g.undo() && !g.hint(e) && !g.fillNotes() && !g.tap(other) && !g.paint(1), "biten oyunda hamle yapildi");
        g.resume(0);
        check(!g.running, "biten oyunda sure basladi");
        Game lostCopy = new Game();
        check(lostCopy.decode(g.encode(0)) && lostCopy.lost(), "kaybedilen oyun kayittan donunce bitmemis");
        g.limited = false;
        check(!g.lost() && g.undo() && g.value[other] == 0, "hak kapatilinca oyun devam etmedi");
        g.limited = true;
        check(g.lost(), "hak acilinca sayac sifirlandi");
        g.restart();
        check(g.mistakes == 0 && g.slips == 0 && !g.lost() && g.limited, "bastan baslatma sayaci sifirlamadi");
        Game loose = new Game();
        loose.start(puzzle, e.solution, 1);
        loose.select(cell);
        check(loose.enter(wrong) && loose.enter(wrong) && loose.enter(wrong) && loose.slips == 2 && loose.mistakes == 0 && !loose.lost(), "hata hakki kapaliyken toplam hata sayilmadi");
        loose.limited = true;
        check(!loose.lost(), "sonradan acilan hak eski hatalari saydi");
        loose.limited = false;
        String looseSave = loose.encode(0);
        Game looseCopy = new Game();
        check(looseCopy.decode(looseSave) && looseCopy.slips == 2 && looseCopy.mistakes == 0, "toplam hata kayittan donmedi");
        check(looseCopy.decode(looseSave.substring(0, looseSave.lastIndexOf('|'))) && looseCopy.active && looseCopy.slips == 0 && !looseCopy.assisted, "toplam hatasiz eski kayit okunmadi");
        Game idle = new Game();
        idle.limited = true;
        Game idleCopy = new Game();
        check(idleCopy.decode(idle.encode(0)) && !idleCopy.active && idleCopy.limited, "oyunsuz kayitta hata hakki ayari kayboldu");
    }

    static void assistTests(Sudoku e) {
        int[] puzzle = e.generate(2);
        Game g = new Game();
        g.start(puzzle, e.solution, 2);
        g.limited = true;
        check(!g.assisted, "yeni oyun ipuclu basladi");
        int cell = firstEmpty(puzzle);
        g.select(cell);
        int wrong = e.solution[cell] == 9 ? 1 : e.solution[cell] + 1;
        check(g.enter(wrong) && g.undo() && !g.assisted, "hamle ve geri al ipucu sayildi");
        check(g.fillNotes() && !g.assisted, "not doldurma ipucu sayildi");
        Game h = new Game();
        check(h.decode(g.encode(0)) && h.active && !h.assisted && h.limited, "ipucusuz kayit okunmadi");
        check(g.hint(e) && g.assisted, "ipucu isaretlenmedi");
        g.mistakes = 1;
        String aided = g.encode(0);
        check(h.decode(aided) && h.assisted && h.limited && h.mistakes == 1 && aided.equals(h.encode(0)), "ipucu isareti kayittan donmedi");
        Game legacy = new Game();
        check(legacy.decode(aided.substring(0, aided.lastIndexOf('|', aided.lastIndexOf('|') - 1))) && legacy.active && !legacy.assisted && legacy.limited && legacy.mistakes == 1, "ipucu alansiz eski kayit okunmadi");
        g.restart();
        check(g.assisted, "bastan baslatma ipucu isaretini sildi");
        check(Game.half(aided, 2, null), "ipuclu yarim oyun taninmadi");
        Game half = new Game();
        check(half.loadHalf(aided, 2, null) && half.assisted, "yarim oyun ipucu isaretini kaybetti");
        g.start(puzzle, e.solution, 2);
        check(!g.assisted, "yeni oyun ipucu isaretini tasidi");
        Game wrongHint = new Game();
        wrongHint.start(puzzle, e.solution, 2);
        wrongHint.select(cell);
        check(wrongHint.enter(wrong) && wrongHint.hint(e) && wrongHint.hintKind == Game.HINT_WRONG && wrongHint.assisted, "yanlis gosteren ipucu isaretlenmedi");
        Game idle = new Game();
        idle.limited = true;
        idle.assisted = true;
        Game idleCopy = new Game();
        check(idleCopy.decode(idle.encode(0)) && !idleCopy.active && idleCopy.limited, "oyunsuz kayitta hata hakki yeni alanla kayboldu");
    }

    static void gameTests(Sudoku e) {
        int[] puzzle = e.generate(1);
        Game g = new Game();
        g.start(puzzle, e.solution, 1);
        int cell = firstEmpty(puzzle);
        int right = e.solution[cell];
        int wrong = right == 9 ? 1 : right + 1;
        g.select(cell);
        check(g.enter(wrong), "rakam girilemedi");
        check(g.value[cell] == wrong && g.wrong(cell), "yanlis rakam isaretlenmedi");
        check(g.hint(e) && g.hintKind == Game.HINT_WRONG && g.hintCell == cell, "yanlis rakam ipucusu gelmedi");
        check(g.undo() && g.value[cell] == 0 && g.selected == cell, "geri al degeri dondurmedi");
        g.noteMode = true;
        check(g.enter(right) && g.notes[cell] == Sudoku.bit(right), "not yazilmadi");
        check(g.enter(right) && g.notes[cell] == 0, "not kapanmadi");
        g.noteMode = false;
        check(g.fillNotes(), "notlar dolmadi");
        for (int i = 0; i < 81; i++) {
            if (g.value[i] == 0) check(g.notes[i] == Sudoku.candidates(g.value, i), "not adaylari yanlis");
        }
        check(g.fillNotes(), "dolu notlar temizlenmedi");
        for (int i = 0; i < 81; i++) check(g.notes[i] == 0, "notlar temizlenmedi");
        check(!g.noteMode, "notlar gizlenince not kipi kapanmadi");
        check(g.fillNotes(), "notlar tekrar dolmadi");
        check(g.noteMode && !g.cornerMode, "not kipi acilmadi");
        int wiped = Sudoku.bit(wrong);
        for (int d = 1; d <= 9; d++) if (d != right && (g.notes[cell] & Sudoku.bit(d)) != 0) wiped = Sudoku.bit(d);
        boolean had = (g.notes[cell] & wiped) != 0;
        g.select(Game.NONE);
        g.select(cell);
        if (had) check(g.enter(Integer.numberOfTrailingZeros(wiped) + 1), "not elenmedi");
        check(g.fillNotes() && g.notes[cell] == 0 && !g.noteMode, "notlar gizlenmedi");
        Game back = new Game();
        check(back.decode(g.encode(0)), "gizli notlu kayit okunmadi");
        check(back.fillNotes() && back.notes[cell] == (Sudoku.candidates(back.value, cell) & ~wiped), "kayittan eleme geri gelmedi");
        check(g.undo() && g.noteMode && g.notes[cell] == (Sudoku.candidates(g.value, cell) & ~wiped), "gizleme geri alinmadi");
        check(g.fillNotes() && g.fillNotes() && g.notes[cell] == (Sudoku.candidates(g.value, cell) & ~wiped), "eleme kayboldu");
        if (had) check(g.enter(Integer.numberOfTrailingZeros(wiped) + 1), "elenen not geri yazilmadi");
        check(g.hint(e) && g.hintActive() && g.hintKind == Game.HINT_PLACE, "yerlestirme ipucusu gelmedi");
        int hc = g.hintCell;
        int hd = g.hintDigit;
        check(hd == e.solution[hc], "ipucu rakami yanlis");
        check(g.hint(e) && g.value[hc] == hd, "ikinci basis rakami koymadi");
        for (int p : Sudoku.PEERS[hc]) check((g.notes[p] & Sudoku.bit(hd)) == 0, "es hucre notu silinmedi");
        check(g.undo() && g.value[hc] == 0 && g.notes[hc] == Sudoku.candidates(g.value, hc), "ipucu geri alinamadi");
        g.resume(0);
        g.pause(500);
        check(g.time(9999) == 500, "sure yanlis");
        String saved = g.encode(1000);
        Game h = new Game();
        check(h.decode(saved), "kayit okunamadi");
        check(saved.equals(h.encode(0)), "kayit gidip gelince degisti");
        check(h.history.size() == g.history.size() && h.undo(), "kayittan sonra geri al yok");
        check(!new Game().decode("bozuk"), "bozuk kayit kabul edildi");
        check(!new Game().decode(saved.substring(0, 100)), "kesik kayit kabul edildi");
        Game empty = new Game();
        check(empty.decode("0|0|0|0|0|-1|0|||||0") && !empty.active && !empty.showErrors, "bos kayit okunamadi");
        for (int i = 0; i < 81; i++) {
            if (g.value[i] != 0) continue;
            g.select(i);
            check(g.enter(e.solution[i]), "cozum girilemedi");
        }
        check(g.solved && g.selected == Game.NONE, "cozuldu isareti yok");
        check(!g.enter(1) && !g.undo(), "cozulmus oyunda hamle yapildi");
        g.restart();
        check(!g.solved && g.history.isEmpty() && g.selected == Game.NONE && g.elapsed == 0 && Arrays.equals(g.value, g.given), "bastan baslatma sifirlamadi");
        for (int i = 0; i < 81; i++) check(g.notes[i] == 0, "bastan baslatma notlari silmedi");
        g.select(cell);
        check(g.enter(right) && g.value[cell] == right, "bastan baslatilan oyunda hamle yapilamadi");
        System.out.println("Oyun durumu testleri gecti");
    }

    static void cornerTests(Sudoku e) {
        int[] puzzle = e.generate(1);
        Game g = new Game();
        g.start(puzzle, e.solution, 1);
        int cell = firstEmpty(puzzle);
        int d = e.solution[cell];
        int peer = -1;
        for (int p : Sudoku.PEERS[cell]) if (puzzle[p] == 0) { peer = p; break; }
        g.cycleNotes();
        g.cycleNotes();
        check(g.noteMode && g.cornerMode, "not dongusu koseye gelmedi");
        g.select(peer);
        check(g.enter(d) && g.corner[peer] == Sudoku.bit(d) && g.notes[peer] == 0, "kose notu yazilmadi");
        g.cycleNotes();
        check(!g.noteMode && !g.cornerMode, "not dongusu kapanmadi");
        g.select(cell);
        check(g.enter(d) && g.corner[peer] == 0, "yerlestirince kose notu eslerden silinmedi");
        check(g.undo() && g.value[cell] == 0 && g.corner[peer] == Sudoku.bit(d), "geri al kose notunu donmedi");
        g.select(peer);
        check(g.erase() && g.corner[peer] == 0, "sil kose notunu silmedi");
        check(g.undo() && g.corner[peer] == Sudoku.bit(d), "silmeyi geri al kose notunu donmedi");
        check(g.paint(3) && g.color[peer] == 3 && g.paint(3) && g.color[peer] == 0, "boya acilip kapanmadi");
        check(g.paint(5), "boya calismadi");
        g.tap(peer);
        check(g.selected == Game.NONE && !g.paint(2) && g.brush == 2 && g.color[peer] == 5, "secim yokken renk kilitlenmedi");
        check(g.tap(cell) && g.color[cell] == 2 && g.selected == Game.NONE, "kilitli renk dokunulan kareyi boyamadi");
        check(g.tap(cell) && g.color[cell] == 0, "kilitli renkle ikinci dokunus boyayi silmedi");
        g.select(cell);
        check(g.selected == Game.NONE, "renk kilitliyken kare secildi");
        check(!g.paint(4) && g.brush == 4 && g.tap(peer) && g.color[peer] == 4, "kilitliyken baska renge gecilmedi");
        check(!g.paint(0) && g.brush == 0 && g.tap(peer) && g.color[peer] == 0, "kilitli silgi boyayi silmedi");
        check(!g.paint(0) && g.brush == Game.NONE, "ayni renge ikinci basis kilidi acmadi");
        g.tap(peer);
        check(g.selected == peer && g.paint(5) && g.color[peer] == 5 && g.brush == Game.NONE, "secili kareye boya bozuldu");
        g.tap(peer);
        check(!g.paint(3) && g.hint(e) && g.brush == Game.NONE, "ipucu renk kilidini acmadi");
        g.select(peer);
        String saved = g.encode(0);
        Game h = new Game();
        check(h.decode(saved), "yeni kayit okunmadi");
        check(Arrays.equals(h.corner, g.corner) && Arrays.equals(h.color, g.color) && h.history.size() == g.history.size(), "kose ve renk kayittan donmedi");
        for (int k = 0; k < g.history.size(); k++) check(Arrays.equals(h.history.get(k), g.history.get(k)), "gecmis kayittan farkli dondu");
        String[] f = saved.split("\\|", -1);
        int n = Integer.parseInt(f[11]);
        StringBuilder old = new StringBuilder();
        for (int k = 0; k < 12; k++) old.append(k > 0 ? "|" : "").append(f[k]);
        for (int k = 0; k < n; k++) {
            String[] parts = f[12 + k].split(",");
            StringBuilder r = new StringBuilder();
            for (int i = 0; i < parts.length; i += 4) r.append(i > 0 ? "," : "").append(parts[i]).append(',').append(parts[i + 1]).append(',').append(parts[i + 2]);
            old.append('|').append(r);
        }
        Game k2 = new Game();
        check(k2.decode(old.toString()) && k2.history.size() == n, "eski kayit okunmadi");
        for (int i = 0; i < 81; i++) check(k2.corner[i] == 0 && k2.color[i] == 0, "eski kayitta kose ya da renk dolu");
        for (int[] r : k2.history) check(r.length % 4 == 0, "eski kayit gecmisi dortlu degil");
        g.restart();
        for (int i = 0; i < 81; i++) check(g.corner[i] == 0 && g.color[i] == 0, "bastan basla kose ve rengi silmedi");
        System.out.println("Kose notu ve renk testleri gecti");
    }

    static void stickyTests(Sudoku e) {
        int[] puzzle = e.generate(0);
        Game g = new Game();
        g.start(puzzle, e.solution, 0);
        int a = firstEmpty(puzzle);
        int b = a + 1;
        while (puzzle[b] != 0) b++;
        int d = e.solution[a];
        int other = d == 9 ? 1 : d + 1;
        int c = b + 1;
        while (puzzle[c] != 0) c++;
        int n = c + 1;
        while (puzzle[n] != 0) n++;
        check(!g.key(d) && g.sticky == d, "secim yokken tus kilitlemedi");
        check(g.tap(a) && g.value[a] == d && g.selected == Game.NONE, "kilitli rakam hucreye yazilmadi veya hucre secili kaldi");
        check(!g.tap(a) && g.value[a] == d && g.sticky == d, "kilitliyken dolu hucreye dokunus rakami degistirdi");
        check(g.tap(b) && g.value[b] == d, "ikinci hucreye yazilmadi");
        g.select(a);
        check(g.selected == Game.NONE, "kilitliyken surukleme hucre secti");
        check(g.undo() && g.value[b] == 0 && g.sticky == d && g.selected == Game.NONE, "kilitli geri alma kilidi veya secimi bozdu");
        check(g.tap(b) && g.value[b] == d, "geri almadan sonra yazilmadi");
        check(!g.key(d) && g.sticky == 0 && g.value[b] == d, "tusa tekrar basinca kilit acilmadi");
        check(g.undo() && g.value[b] == 0 && g.selected == b, "kilitli yazim geri alinamadi");
        check(g.key(d) && g.value[b] == d && g.sticky == 0, "secili hucreye tusla yazilmadi");
        check(!g.key(d) && g.sticky == d && g.value[b] == d && g.selected == Game.NONE, "secili hucrede ayni tus kilitlemedi");
        g.sticky = 0;
        g.select(b);
        g.noteMode = true;
        check(!g.key(d) && g.sticky == d && g.value[b] == d && g.selected == Game.NONE, "not modunda ayni tus kilitlemedi");
        g.noteMode = false;
        g.sticky = 0;
        g.select(b);
        check(g.key(other) && g.value[b] == other && g.sticky == 0, "secili hucrede baska tus yazmadi");
        check(g.erase() && g.value[b] == 0, "secili hucre silinmedi");
        check(!g.tap(b) && g.selected == Game.NONE, "secili hucreye dokununca secim kalkmadi");
        check(!g.tap(b) && g.selected == b, "dokunus secmedi");
        int given = 0;
        while (puzzle[given] == 0) given++;
        int givenDigit = puzzle[given];
        check(!g.tap(given) && g.selected == given, "verilen hucre secilmedi");
        check(!g.key(other) && g.sticky == 0 && g.selected == given, "verilen hucre seciliyken tus kilitledi");
        check(!g.key(givenDigit) && g.selected == Game.NONE && g.sticky == (g.remaining(givenDigit) > 0 ? givenDigit : 0), "verilen hucrede ayni tus kilitlemedi");
        g.sticky = 0;
        g.select(given);
        check(!g.tap(given) && g.selected == Game.NONE, "verilen hucrede secim kalkmadi");
        check(!g.key(other) && g.sticky == other, "secim yokken kilitlenmedi");
        check(!g.tap(given) && g.value[given] == givenDigit && g.selected == Game.NONE
            && g.sticky == (g.remaining(givenDigit) > 0 ? givenDigit : other), "verilen hucreye dokununca kilit o rakama gecmedi");
        int right = e.solution[c];
        int bad = right == 9 ? 1 : right + 1;
        g.sticky = bad;
        check(g.tap(c) && g.value[c] == bad && g.wrong(c), "yanlis rakam yazilmadi");
        g.sticky = right;
        check(g.tap(c) && g.value[c] == right && !g.wrong(c), "kilitliyken yanlis rakam duzeltilemedi");
        g.sticky = 0;
        check(!g.key(other) && g.sticky == other, "kilitlenmedi");
        g.noteMode = true;
        check(g.tap(n) && g.notes[n] == Sudoku.bit(other), "kilitli rakam not olarak yazilmadi");
        check(g.tap(n) && g.notes[n] == 0, "kilitli not kapanmadi");
        check(!g.tap(a) && g.sticky == d && g.value[a] == d, "not kipinde dolu hucreye dokunus kilidi o rakama gecirmedi");
        g.noteMode = false;
        check(!g.key(d) && g.sticky == 0, "kilit acilmadi");
        check(!g.key(d) && g.sticky == d, "tekrar kilitlenmedi");
        check(g.hint(e) && g.sticky == 0 && g.selected == g.hintCell, "ipucu kilidi acmadi");
        g.select(Game.NONE);
        check(!g.key(d) && g.sticky == d, "ipucudan sonra kilitlenmedi");
        for (int i = 0; i < 81; i++) if (g.value[i] == 0 && e.solution[i] == d) check(g.tap(i), "rakam tamamlanirken yazilamadi");
        check(g.remaining(d) == 0 && g.sticky == 0, "rakam tamamlaninca kilit acilmadi");
        check(!g.key(d) && g.sticky == 0, "tamamlanan rakam kilitlendi");
        for (int i = 0; i < 81; i++) {
            if (g.value[i] != 0) continue;
            g.sticky = e.solution[i];
            check(g.tap(i), "cozum kilitli yazilamadi");
        }
        check(g.solved && g.sticky == 0, "cozulunce kilit acilmadi");
        check(!g.tap(a) && !g.key(d) && g.sticky == 0, "cozulmus oyunda kilit calisti");
        Game s = new Game();
        s.start(puzzle, e.solution, 0);
        s.showErrors = true;
        s.select(a);
        check(s.key(d) && s.settled(a), "dogru rakam yerlesmedi");
        check(!s.key(other) && s.value[a] == d && s.selected == Game.NONE && s.sticky == other, "dogru karede rakam kilitlenmedi");
        s.sticky = 0;
        s.select(a);
        check(!s.erase() && s.value[a] == d, "dogru rakam silindi");
        s.sticky = other;
        check(!s.tap(a) && s.value[a] == d && s.sticky == d, "kilitliyken dogru rakam degisti");
        s.sticky = 0;
        check(s.undo() && s.value[a] == 0, "dogru rakam geri alinamadi");
        s.showErrors = false;
        s.select(a);
        check(s.key(d) && !s.settled(a) && s.key(other) && s.value[a] == other, "yanlislar gizliyken rakam degismedi");
        Game q = new Game();
        q.start(puzzle, e.solution, 0);
        q.noteMode = true;
        q.sticky = d;
        check(q.tap(a) && q.notes[a] != 0 && q.erase() && q.notes[a] == 0 && q.sticky == d, "kilitliyken sil son notu silmedi");
        q.sticky = 0;
        q.select(a);
        check(q.key(d) && q.notes[a] != 0 && !q.tap(a) && q.selected == Game.NONE && q.erase() && q.notes[a] == 0 && q.undo() && q.notes[a] != 0, "secim yokken sil notlari temizlemedi");
        System.out.println("Rakam once testleri gecti");
    }

    static void sharedPuzzleTests() {
        Sudoku engine = new Sudoku(20261229);
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            int[] puzzle = engine.generate(level);
            String text = digits(puzzle);
            int[] parsed = SharedPuzzle.parse(text);
            check(Arrays.equals(parsed, puzzle) && Arrays.equals(SharedPuzzle.parse(text.replace('0', '.')), puzzle), "paylasilan bulmaca okunamadi");
            SharedPuzzle shared = SharedPuzzle.read(parsed);
            check(shared != null && Arrays.equals(shared.solution, engine.solution) && shared.level == level, "paylasilan bulmacanin cozumu ya da seviyesi farkli: " + level);
        }
        check(SharedPuzzle.parse("") == null && SharedPuzzle.parse("12") == null, "kisa metin bulmaca sayildi");
        check(SharedPuzzle.parse(digits(new int[82])) == null, "uzun metin bulmaca sayildi");
        int[] clash = new int[81];
        clash[0] = clash[8] = 5;
        check(SharedPuzzle.parse(digits(clash)) == null, "cakisan rakamlar kabul edildi");
        check(SharedPuzzle.read(new int[81]) == null, "cok cozumlu bulmaca kabul edildi");
        System.out.println("Paylasilan bulmaca testleri gecti");
    }

    static int firstEmpty(int[] values) {
        for (int i = 0; i < 81; i++) if (values[i] == 0) return i;
        return -1;
    }
}
