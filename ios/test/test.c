#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../Sudoku.h"
#include "../Game.h"
#include "../Awake.h"
#include "../Explain.h"
#include "../ExplainTexts.h"
#include "explain_examples.h"
#include <zlib.h>

static int failures;
static const char *LEVEL_NAMES[] = {"Kolay", "Orta", "Zor", "Uzman", "Usta"};

static void check(int ok, const char *what) {
    if (ok) return;
    failures++;
    if (failures <= 20) printf("HATA: %s\n", what);
}

static int count(const int *values) {
    int n = 0;
    for (int i = 0; i < 81; i++) if (values[i] != 0) n++;
    return n;
}

static int firstEmpty(const int *values) {
    for (int i = 0; i < 81; i++) if (values[i] == 0) return i;
    return -1;
}

static double nowMs(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static int verifiedRate(Sudoku *e, const int *puzzle, const int *solution) {
    sudoku_load(e, puzzle);
    int max = 0;
    while (!sudoku_complete(e)) {
        check(!sudoku_stuck(e), "cikmaz sokak");
        int t = sudoku_step(e);
        check(t >= 0, "mantikla cozulemedi");
        if (t < 0) return -1;
        check(e->stepRating >= SUDOKU_TECH_BASE[t], "adim derecesi taban altinda");
        if (e->stepRating > max) max = e->stepRating;
        for (int i = 0; i < 81; i++) {
            if (e->lv[i] != 0) check(e->lv[i] == solution[i], "yanlis yerlestirme");
            else check((e->lc[i] & sudoku_bit(solution[i])) != 0, "dogru rakam elendi");
        }
    }
    return max;
}

static int sameUnit(int unit, int a, int b) {
    return unit == 0 ? SUDOKU_ROW[a] == SUDOKU_ROW[b] : unit == 1 ? SUDOKU_COL[a] == SUDOKU_COL[b] : SUDOKU_BOX[a] == SUDOKU_BOX[b];
}

static void crossCheck(const Sudoku *e, const int *values, const int *solution) {
    int c = e->stepCell;
    int b = 1 << (e->stepDigit - 1);
    int any = 0;
    for (int j = 0; j < 81; j++) {
        if (e->hintCross[j] == 0) continue;
        any = 1;
        check(values[j] == 0, "ipucu dolu kareyi ciziyor");
        check((e->hintCross[j] & (1 << (solution[j] - 1))) == 0, "ipucu dogru rakami ciziyor");
        check((e->hintCross[j] & ~sudoku_candidates(values, j)) == 0, "ipucu zaten olmayan adayi ciziyor");
    }
    check(any == (e->hintTech > 0), "cizik ve teknik uyusmuyor");
    if (e->stepUnit <= 2) {
        for (int j = 0; j < 81; j++) {
            if (j == c || values[j] != 0 || !sameUnit(e->stepUnit, c, j) || (sudoku_candidates(values, j) & b) == 0) continue;
            check((e->hintCross[j] & b) != 0, "birimde cizilmemis baska yer kaldi");
        }
    } else {
        check((sudoku_candidates(values, c) & ~e->hintCross[c]) == b, "karede cizilmemis baska aday kaldi");
    }
}

static void hintWalk(Sudoku *e, const int *puzzle, const int *solution) {
    int values[81];
    memcpy(values, puzzle, sizeof(values));
    int steps = 0;
    while (count(values) < 81) {
        check(sudoku_hint(e, values, puzzle), "ipucu bulunamadi");
        if (values[e->stepCell] != 0) {
            check(0, "ipucu dolu hucreye geldi");
            return;
        }
        check(solution[e->stepCell] == e->stepDigit, "ipucu rakami yanlis");
        check(e->hintTech >= 0 && e->hintTech < SUDOKU_TECH_COUNT, "ipucu teknigi aralik disi");
        crossCheck(e, values, solution);
        values[e->stepCell] = e->stepDigit;
        if (++steps > 81) {
            check(0, "ipucu yuruyusu bitmedi");
            return;
        }
    }
}

static void mistakeTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 1, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 1);
    g.limited = 1;
    g.showErrors = 0;
    int cell = firstEmpty(puzzle);
    int right = e->solution[cell];
    int wrong = right == 9 ? 1 : right + 1;
    game_select(&g, cell);
    check(game_enter(&g, wrong) && g.mistakes == 1 && game_wrong(&g, cell) && !game_lost(&g), "yanlis sayilmadi");
    check(game_enter(&g, wrong) && g.value[cell] == 0 && g.mistakes == 1, "rakami kaldirmak sayaci degistirdi");
    check(game_enter(&g, wrong) && g.mistakes == 2, "ikinci yanlis sayilmadi");
    check(game_undo(&g) && g.value[cell] == 0 && g.mistakes == 2, "geri al sayaci dusurdu");
    char *saved = game_encode(&g, 0);
    Game h;
    game_init(&h);
    char *again = NULL;
    check(g.slips == 2, "toplam hata sayilmadi");
    check(game_decode(&h, saved) && h.limited && h.mistakes == 2 && h.slips == 2 && strcmp(saved, again = game_encode(&h, 0)) == 0, "hata hakki kaydi gidip gelmedi");
    char *legacy = strdup(saved);
    *strrchr(legacy, '|') = 0;
    *strrchr(legacy, '|') = 0;
    *strrchr(legacy, '|') = 0;
    *strrchr(legacy, '|') = 0;
    Game old;
    game_init(&old);
    check(game_decode(&old, legacy) && old.active && !old.limited && old.mistakes == 0, "hata hakkisiz eski kayit okunmadi");
    game_select(&g, cell);
    check(game_enter(&g, right) && g.mistakes == 2, "dogru rakam sayildi");
    int other = GAME_NONE;
    for (int i = cell + 1; i < 81 && other < 0; i++) if (g.value[i] == 0) other = i;
    int miss = e->solution[other] == 9 ? 1 : e->solution[other] + 1;
    game_select(&g, other);
    check(game_enter(&g, miss) && g.mistakes == 3 && game_lost(&g) && game_over(&g) && !g.solved && g.selected == GAME_NONE, "ucuncu yanlista oyun bitmedi");
    game_select(&g, other);
    check(!game_enter(&g, right) && !game_erase(&g) && !game_undo(&g) && !game_hint(&g, e) && !game_fill_notes(&g) && !game_tap(&g, other) && !game_paint(&g, 1), "biten oyunda hamle yapildi");
    game_resume(&g, 0);
    check(!g.running, "biten oyunda sure basladi");
    char *lostSave = game_encode(&g, 0);
    Game lostCopy;
    game_init(&lostCopy);
    check(game_decode(&lostCopy, lostSave) && game_lost(&lostCopy), "kaybedilen oyun kayittan donunce bitmemis");
    g.limited = 0;
    check(!game_lost(&g) && game_undo(&g) && g.value[other] == 0, "hak kapatilinca oyun devam etmedi");
    g.limited = 1;
    check(game_lost(&g), "hak acilinca sayac sifirlandi");
    game_restart(&g);
    check(g.mistakes == 0 && g.slips == 0 && !game_lost(&g) && g.limited, "bastan baslatma sayaci sifirlamadi");
    Game loose;
    game_init(&loose);
    game_start(&loose, puzzle, e->solution, 1);
    game_select(&loose, cell);
    check(game_enter(&loose, wrong) && game_enter(&loose, wrong) && game_enter(&loose, wrong) && loose.slips == 2 && loose.mistakes == 0 && !game_lost(&loose), "hata hakki kapaliyken toplam hata sayilmadi");
    loose.limited = 1;
    check(!game_lost(&loose), "sonradan acilan hak eski hatalari saydi");
    loose.limited = 0;
    char *looseSave = game_encode(&loose, 0);
    Game looseCopy;
    game_init(&looseCopy);
    check(game_decode(&looseCopy, looseSave) && looseCopy.slips == 2 && looseCopy.mistakes == 0, "toplam hata kayittan donmedi");
    char *noSlips = strdup(looseSave);
    *strrchr(noSlips, '|') = 0;
    check(game_decode(&looseCopy, noSlips) && looseCopy.active && looseCopy.slips == 0 && !looseCopy.assisted, "toplam hatasiz eski kayit okunmadi");
    free(noSlips);
    free(looseSave);
    game_free(&looseCopy);
    game_free(&loose);
    Game idle;
    game_init(&idle);
    idle.limited = 1;
    char *idleSave = game_encode(&idle, 0);
    Game idleCopy;
    game_init(&idleCopy);
    check(game_decode(&idleCopy, idleSave) && !idleCopy.active && idleCopy.limited, "oyunsuz kayitta hata hakki ayari kayboldu");
    free(saved);
    free(again);
    free(legacy);
    free(lostSave);
    free(idleSave);
    game_free(&g);
    game_free(&h);
    game_free(&old);
    game_free(&lostCopy);
    game_free(&idle);
    game_free(&idleCopy);
}

static void gameTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 1, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 1);
    int cell = firstEmpty(puzzle);
    int right = e->solution[cell];
    int wrong = right == 9 ? 1 : right + 1;
    game_select(&g, cell);
    check(game_enter(&g, wrong), "rakam girilemedi");
    check(g.value[cell] == wrong && game_wrong(&g, cell), "yanlis rakam isaretlenmedi");
    check(game_hint(&g, e) && g.hintKind == HINT_WRONG && g.hintCell == cell, "yanlis rakam ipucusu gelmedi");
    check(game_undo(&g) && g.value[cell] == 0 && g.selected == cell, "geri al degeri dondurmedi");
    g.noteMode = 1;
    check(game_enter(&g, right) && g.notes[cell] == sudoku_bit(right), "not yazilmadi");
    check(game_enter(&g, right) && g.notes[cell] == 0, "not kapanmadi");
    g.noteMode = 0;
    check(game_fill_notes(&g), "notlar dolmadi");
    for (int i = 0; i < 81; i++) {
        if (g.value[i] == 0) check(g.notes[i] == sudoku_candidates(g.value, i), "not adaylari yanlis");
    }
    check(game_fill_notes(&g), "dolu notlar temizlenmedi");
    for (int i = 0; i < 81; i++) check(g.notes[i] == 0, "notlar temizlenmedi");
    check(!g.noteMode, "notlar gizlenince not kipi kapanmadi");
    check(game_fill_notes(&g), "notlar tekrar dolmadi");
    check(g.noteMode && !g.cornerMode, "not kipi acilmadi");
    int gone = 0;
    for (int d = 1; d <= 9; d++) if (d != right && (g.notes[cell] & sudoku_bit(d))) gone = d;
    int lost = gone ? sudoku_bit(gone) : 0;
    game_select(&g, cell);
    if (gone) check(game_enter(&g, gone), "not elenmedi");
    check(game_fill_notes(&g) && g.notes[cell] == 0 && !g.noteMode, "notlar gizlenmedi");
    Game back;
    game_init(&back);
    char *hiddenText = game_encode(&g, 0);
    check(game_decode(&back, hiddenText), "gizli notlu kayit okunmadi");
    free(hiddenText);
    check(game_fill_notes(&back) && back.notes[cell] == (sudoku_candidates(back.value, cell) & ~lost), "kayittan eleme geri gelmedi");
    game_free(&back);
    check(game_undo(&g) && g.noteMode && g.notes[cell] == (sudoku_candidates(g.value, cell) & ~lost), "gizleme geri alinmadi");
    check(game_fill_notes(&g) && game_fill_notes(&g) && g.notes[cell] == (sudoku_candidates(g.value, cell) & ~lost), "eleme kayboldu");
    game_select(&g, cell);
    if (gone) check(game_enter(&g, gone), "elenen not geri yazilmadi");
    check(game_hint(&g, e) && game_hint_active(&g) && g.hintKind == HINT_PLACE, "yerlestirme ipucusu gelmedi");
    int hc = g.hintCell;
    int hd = g.hintDigit;
    check(hd == e->solution[hc], "ipucu rakami yanlis");
    check(game_hint(&g, e) && g.value[hc] == hd, "ikinci basis rakami koymadi");
    for (int k = 0; k < 20; k++) check((g.notes[SUDOKU_PEERS[hc][k]] & sudoku_bit(hd)) == 0, "es hucre notu silinmedi");
    check(game_undo(&g) && g.value[hc] == 0 && g.notes[hc] == sudoku_candidates(g.value, hc), "ipucu geri alinamadi");
    game_resume(&g, 0);
    game_pause(&g, 500);
    check(game_time(&g, 9999) == 500, "sure yanlis");
    char *saved = game_encode(&g, 1000);
    Game h;
    game_init(&h);
    check(game_decode(&h, saved), "kayit okunamadi");
    char *again = game_encode(&h, 0);
    check(strcmp(saved, again) == 0, "kayit gidip gelince degisti");
    check(h.histCount == g.histCount && game_undo(&h), "kayittan sonra geri al yok");
    Game broken;
    game_init(&broken);
    check(!game_decode(&broken, "bozuk"), "bozuk kayit kabul edildi");
    char cut[101];
    memcpy(cut, saved, 100);
    cut[100] = 0;
    check(!game_decode(&broken, cut), "kesik kayit kabul edildi");
    Game empty;
    game_init(&empty);
    check(game_decode(&empty, "0|0|0|0|0|-1|0|||||0") && !empty.active && !empty.showErrors, "bos kayit okunamadi");
    free(saved);
    free(again);
    for (int i = 0; i < 81; i++) {
        if (g.value[i] != 0) continue;
        game_select(&g, i);
        check(game_enter(&g, e->solution[i]), "cozum girilemedi");
    }
    check(g.solved && g.selected == GAME_NONE, "cozuldu isareti yok");
    check(!game_enter(&g, 1) && !game_undo(&g), "cozulmus oyunda hamle yapildi");
    game_restart(&g);
    check(!g.solved && g.histCount == 0 && g.selected == GAME_NONE && g.elapsed == 0 && memcmp(g.value, g.given, sizeof(g.value)) == 0, "bastan baslatma sifirlamadi");
    for (int i = 0; i < 81; i++) check(g.notes[i] == 0, "bastan baslatma notlari silmedi");
    game_select(&g, cell);
    check(game_enter(&g, right) && g.value[cell] == right, "bastan baslatilan oyunda hamle yapilamadi");
    game_free(&g);
    game_free(&h);
    game_free(&broken);
    game_free(&empty);
    printf("Oyun durumu testleri gecti\n");
}

static void cornerTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 1, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 1);
    int cell = firstEmpty(puzzle);
    int d = e->solution[cell];
    int peer = -1;
    for (int k = 0; k < 20 && peer < 0; k++) if (puzzle[SUDOKU_PEERS[cell][k]] == 0) peer = SUDOKU_PEERS[cell][k];
    game_cycle_notes(&g);
    game_cycle_notes(&g);
    check(g.noteMode && g.cornerMode, "not dongusu koseye gelmedi");
    game_select(&g, peer);
    check(game_enter(&g, d) && g.corner[peer] == sudoku_bit(d) && g.notes[peer] == 0, "kose notu yazilmadi");
    game_cycle_notes(&g);
    check(!g.noteMode && !g.cornerMode, "not dongusu kapanmadi");
    game_select(&g, cell);
    check(game_enter(&g, d) && g.corner[peer] == 0, "yerlestirince kose notu eslerden silinmedi");
    check(game_undo(&g) && g.value[cell] == 0 && g.corner[peer] == sudoku_bit(d), "geri al kose notunu donmedi");
    game_select(&g, peer);
    check(game_erase(&g) && g.corner[peer] == 0, "sil kose notunu silmedi");
    check(game_undo(&g) && g.corner[peer] == sudoku_bit(d), "silmeyi geri al kose notunu donmedi");
    check(game_paint(&g, 3) && g.color[peer] == 3 && game_paint(&g, 3) && g.color[peer] == 0, "boya acilip kapanmadi");
    check(game_paint(&g, 5), "boya calismadi");
    game_tap(&g, peer);
    check(g.selected == GAME_NONE && !game_paint(&g, 2) && g.brush == 2 && g.color[peer] == 5, "secim yokken renk kilitlenmedi");
    check(game_tap(&g, cell) && g.color[cell] == 2 && g.selected == GAME_NONE, "kilitli renk dokunulan kareyi boyamadi");
    check(game_tap(&g, cell) && g.color[cell] == 0, "kilitli renkle ikinci dokunus boyayi silmedi");
    game_select(&g, cell);
    check(g.selected == GAME_NONE, "renk kilitliyken kare secildi");
    check(!game_paint(&g, 4) && g.brush == 4 && game_tap(&g, peer) && g.color[peer] == 4, "kilitliyken baska renge gecilmedi");
    check(!game_paint(&g, 0) && g.brush == 0 && game_tap(&g, peer) && g.color[peer] == 0, "kilitli silgi boyayi silmedi");
    check(!game_paint(&g, 0) && g.brush == GAME_NONE, "ayni renge ikinci basis kilidi acmadi");
    game_tap(&g, peer);
    check(g.selected == peer && game_paint(&g, 5) && g.color[peer] == 5 && g.brush == GAME_NONE, "secili kareye boya bozuldu");
    game_tap(&g, peer);
    check(!game_paint(&g, 3) && game_hint(&g, e) && g.brush == GAME_NONE, "ipucu renk kilidini acmadi");
    game_select(&g, peer);
    char *saved = game_encode(&g, 0);
    Game h;
    game_init(&h);
    check(game_decode(&h, saved), "yeni kayit okunmadi");
    check(memcmp(h.corner, g.corner, sizeof(g.corner)) == 0 && memcmp(h.color, g.color, sizeof(g.color)) == 0, "kose ve renk kayittan donmedi");
    check(h.histCount == g.histCount && h.histLen == g.histLen && memcmp(h.hist, g.hist, sizeof(int) * (size_t)g.histLen) == 0, "gecmis kayittan farkli dondu");
    char *copy = strdup(saved);
    char *fields[4096];
    int nf = 0;
    char *cur = copy, *tok;
    while ((tok = strsep(&cur, "|")) != NULL && nf < 4096) fields[nf++] = tok;
    int count = atoi(fields[11]);
    char *old = malloc(strlen(saved) + 1);
    char *w = old;
    for (int k = 0; k < 12; k++) w += sprintf(w, "%s%s", k ? "|" : "", fields[k]);
    for (int k = 0; k < count; k++) {
        int values[324];
        int len = 0;
        char *rec = fields[12 + k], *part;
        while ((part = strsep(&rec, ",")) != NULL) values[len++] = atoi(part);
        *w++ = '|';
        for (int i = 0; i < len; i += 4) w += sprintf(w, "%s%d,%d,%d", i ? "," : "", values[i], values[i + 1], values[i + 2]);
    }
    *w = 0;
    Game k2;
    game_init(&k2);
    check(game_decode(&k2, old) && k2.histCount == count, "eski kayit okunmadi");
    for (int i = 0; i < 81; i++) check(k2.corner[i] == 0 && k2.color[i] == 0, "eski kayitta kose ya da renk dolu");
    check(k2.histLen % 4 == 0, "eski kayit gecmisi dortlu degil");
    game_free(&k2);
    free(old);
    free(copy);
    game_free(&h);
    free(saved);
    game_restart(&g);
    for (int i = 0; i < 81; i++) check(g.corner[i] == 0 && g.color[i] == 0, "bastan basla kose ve rengi silmedi");
    game_free(&g);
    printf("Kose notu ve renk testleri gecti\n");
}

static void stickyTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 0, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 0);
    int a = firstEmpty(puzzle);
    int b = a + 1;
    while (puzzle[b] != 0) b++;
    int d = e->solution[a];
    int other = d == 9 ? 1 : d + 1;
    int c = b + 1;
    while (puzzle[c] != 0) c++;
    int n = c + 1;
    while (puzzle[n] != 0) n++;
    check(!game_key(&g, d) && g.sticky == d, "secim yokken tus kilitlemedi");
    check(game_tap(&g, a) && g.value[a] == d && g.selected == GAME_NONE, "kilitli rakam hucreye yazilmadi veya hucre secili kaldi");
    check(!game_tap(&g, a) && g.value[a] == d && g.sticky == d, "kilitliyken dolu hucreye dokunus rakami degistirdi");
    check(game_tap(&g, b) && g.value[b] == d, "ikinci hucreye yazilmadi");
    game_select(&g, a);
    check(g.selected == GAME_NONE, "kilitliyken surukleme hucre secti");
    check(game_undo(&g) && g.value[b] == 0 && g.sticky == d && g.selected == GAME_NONE, "kilitli geri alma kilidi veya secimi bozdu");
    check(game_tap(&g, b) && g.value[b] == d, "geri almadan sonra yazilmadi");
    check(!game_key(&g, d) && g.sticky == 0 && g.value[b] == d, "tusa tekrar basinca kilit acilmadi");
    check(game_undo(&g) && g.value[b] == 0 && g.selected == b, "kilitli yazim geri alinamadi");
    check(game_key(&g, d) && g.value[b] == d && g.sticky == 0, "secili hucreye tusla yazilmadi");
    check(!game_key(&g, d) && g.sticky == d && g.value[b] == d && g.selected == GAME_NONE, "secili hucrede ayni tus kilitlemedi");
    g.sticky = 0;
    game_select(&g, b);
    g.noteMode = 1;
    check(!game_key(&g, d) && g.sticky == d && g.value[b] == d && g.selected == GAME_NONE, "not modunda ayni tus kilitlemedi");
    g.noteMode = 0;
    g.sticky = 0;
    game_select(&g, b);
    check(game_key(&g, other) && g.value[b] == other && g.sticky == 0, "secili hucrede baska tus yazmadi");
    check(game_erase(&g) && g.value[b] == 0, "secili hucre silinmedi");
    check(!game_tap(&g, b) && g.selected == GAME_NONE, "secili hucreye dokununca secim kalkmadi");
    check(!game_tap(&g, b) && g.selected == b, "dokunus secmedi");
    int given = 0;
    while (puzzle[given] == 0) given++;
    int givenDigit = puzzle[given];
    check(!game_tap(&g, given) && g.selected == given, "verilen hucre secilmedi");
    check(!game_key(&g, other) && g.sticky == 0 && g.selected == given, "verilen hucre seciliyken tus kilitledi");
    check(!game_key(&g, givenDigit) && g.selected == GAME_NONE && g.sticky == (game_remaining(&g, givenDigit) > 0 ? givenDigit : 0), "verilen hucrede ayni tus kilitlemedi");
    g.sticky = 0;
    game_select(&g, given);
    check(!game_tap(&g, given) && g.selected == GAME_NONE, "verilen hucrede secim kalkmadi");
    check(!game_key(&g, other) && g.sticky == other, "secim yokken kilitlenmedi");
    check(!game_tap(&g, given) && g.value[given] == givenDigit && g.selected == GAME_NONE
        && g.sticky == (game_remaining(&g, givenDigit) > 0 ? givenDigit : other), "verilen hucreye dokununca kilit o rakama gecmedi");
    int right = e->solution[c];
    int bad = right == 9 ? 1 : right + 1;
    g.sticky = bad;
    check(game_tap(&g, c) && g.value[c] == bad && game_wrong(&g, c), "yanlis rakam yazilmadi");
    g.sticky = right;
    check(game_tap(&g, c) && g.value[c] == right && !game_wrong(&g, c), "kilitliyken yanlis rakam duzeltilemedi");
    g.sticky = 0;
    check(!game_key(&g, other) && g.sticky == other, "kilitlenmedi");
    g.noteMode = 1;
    check(game_tap(&g, n) && g.notes[n] == sudoku_bit(other), "kilitli rakam not olarak yazilmadi");
    check(game_tap(&g, n) && g.notes[n] == 0, "kilitli not kapanmadi");
    check(!game_tap(&g, a) && g.sticky == d && g.value[a] == d, "not kipinde dolu hucreye dokunus kilidi o rakama gecirmedi");
    g.noteMode = 0;
    check(!game_key(&g, d) && g.sticky == 0, "kilit acilmadi");
    check(!game_key(&g, d) && g.sticky == d, "tekrar kilitlenmedi");
    check(game_hint(&g, e) && g.sticky == 0 && g.selected == g.hintCell, "ipucu kilidi acmadi");
    game_select(&g, GAME_NONE);
    check(!game_key(&g, d) && g.sticky == d, "ipucudan sonra kilitlenmedi");
    for (int i = 0; i < 81; i++) if (g.value[i] == 0 && e->solution[i] == d) check(game_tap(&g, i), "rakam tamamlanirken yazilamadi");
    check(game_remaining(&g, d) == 0 && g.sticky == 0, "rakam tamamlaninca kilit acilmadi");
    check(!game_key(&g, d) && g.sticky == 0, "tamamlanan rakam kilitlendi");
    for (int i = 0; i < 81; i++) {
        if (g.value[i] != 0) continue;
        g.sticky = e->solution[i];
        check(game_tap(&g, i), "cozum kilitli yazilamadi");
    }
    check(g.solved && g.sticky == 0, "cozulunce kilit acilmadi");
    check(!game_tap(&g, a) && !game_key(&g, d) && g.sticky == 0, "cozulmus oyunda kilit calisti");
    game_free(&g);
    Game s;
    game_init(&s);
    game_start(&s, puzzle, e->solution, 0);
    s.showErrors = 1;
    game_select(&s, a);
    check(game_key(&s, d) && game_settled(&s, a), "dogru rakam yerlesmedi");
    check(!game_key(&s, other) && s.value[a] == d && s.selected == GAME_NONE && s.sticky == other, "dogru karede rakam kilitlenmedi");
    s.sticky = 0;
    game_select(&s, a);
    check(!game_erase(&s) && s.value[a] == d, "dogru rakam silindi");
    s.sticky = other;
    check(!game_tap(&s, a) && s.value[a] == d && s.sticky == d, "kilitliyken dogru rakam degisti");
    s.sticky = 0;
    check(game_undo(&s) && s.value[a] == 0, "dogru rakam geri alinamadi");
    s.showErrors = 0;
    game_select(&s, a);
    check(game_key(&s, d) && !game_settled(&s, a) && game_key(&s, other) && s.value[a] == other, "yanlislar gizliyken rakam degismedi");
    game_free(&s);
    Game q;
    game_init(&q);
    game_start(&q, puzzle, e->solution, 0);
    q.noteMode = 1;
    q.sticky = d;
    check(game_tap(&q, a) && q.notes[a] != 0 && game_erase(&q) && q.notes[a] == 0 && q.sticky == d, "kilitliyken sil son notu silmedi");
    q.sticky = 0;
    game_select(&q, a);
    check(game_key(&q, d) && q.notes[a] != 0 && !game_tap(&q, a) && q.selected == GAME_NONE && game_erase(&q) && q.notes[a] == 0 && game_undo(&q) && q.notes[a] != 0, "secim yokken sil notlari temizlemedi");
    game_free(&q);
    printf("Rakam once testleri gecti\n");
}

static void eraseTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 1, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 1);
    int cell = firstEmpty(puzzle);
    int right = e->solution[cell];
    int peer = -1, guard = -1, far = -1;
    for (int k = 0; k < 20 && peer < 0; k++) if (puzzle[SUDOKU_PEERS[cell][k]] == 0) peer = SUDOKU_PEERS[cell][k];
    for (int k = 0; k < 20 && guard < 0; k++) if (puzzle[SUDOKU_PEERS[peer][k]] == 0 && SUDOKU_PEERS[peer][k] != cell) guard = SUDOKU_PEERS[peer][k];
    for (int i = 0; i < 81 && far < 0; i++) if (puzzle[i] == 0 && i != cell && i != peer && i != guard) far = i;
    int wrong = e->solution[peer];
    int other = 1;
    while (other == wrong || other == right) other++;
    int own = sudoku_candidates(g.value, cell);
    g.noteMode = 1;
    game_select(&g, cell);
    for (int d = 1; d <= 9; d++) if (own & sudoku_bit(d)) game_enter(&g, d);
    game_select(&g, peer);
    game_enter(&g, wrong);
    g.noteMode = 0;
    check(g.notes[cell] == own && g.notes[peer] == sudoku_bit(wrong), "sil testi notlari yazilmadi");
    game_select(&g, cell);
    check(game_enter(&g, wrong) && g.notes[cell] == 0 && g.notes[peer] == 0, "yanlis rakam notlari silmedi");
    char *saved = game_encode(&g, 0);
    Game h;
    game_init(&h);
    check(game_decode(&h, saved) && game_erase(&h) && h.notes[cell] == own && h.notes[peer] == sudoku_bit(wrong), "kayittan sonra sil notlari getirmedi");
    free(saved);
    game_free(&h);
    game_select(&g, far);
    check(game_enter(&g, e->solution[far]), "araya hamle girilemedi");
    game_select(&g, cell);
    check(game_erase(&g) && g.value[cell] == 0, "sil rakami silmedi");
    check(g.notes[cell] == (own & sudoku_candidates(g.value, cell)), "sil karenin kendi notlarini getirmedi");
    check(g.notes[peer] == sudoku_bit(wrong), "sil esteki notu getirmedi");
    check(game_undo(&g) && g.value[cell] == wrong && g.notes[cell] == 0 && g.notes[peer] == 0, "silmeyi geri al rakami ve silinen notlari donmedi");
    check(game_enter(&g, right) && g.value[cell] == right && g.notes[peer] == sudoku_bit(wrong), "ustune yazinca eski rakamin notu donmedi");
    check(game_undo(&g) && g.value[cell] == wrong && g.notes[peer] == 0, "ustune yazmayi geri al bozuk");
    check(game_enter(&g, other) && game_erase(&g) && g.value[cell] == 0, "ikinci yanlis silinemedi");
    check(g.notes[cell] == (own & sudoku_candidates(g.value, cell)) && g.notes[peer] == sudoku_bit(wrong), "iki yanlistan sonra sil notlari getirmedi");
    check(game_enter(&g, wrong) && g.notes[peer] == 0, "yanlis rakam tekrar girilemedi");
    g.selected = GAME_NONE;
    game_key(&g, wrong);
    check(g.sticky == wrong && game_tap(&g, cell) && g.value[cell] == 0 && g.notes[peer] == sudoku_bit(wrong), "kilitli rakamla silince not donmedi");
    game_key(&g, wrong);
    check(g.sticky == 0 && game_undo(&g) && g.value[cell] == wrong && g.notes[peer] == 0, "kilitli silmeyi geri al bozuk");
    game_select(&g, guard);
    check(game_enter(&g, wrong), "ayni rakam ese girilemedi");
    game_select(&g, cell);
    check(game_erase(&g) && g.value[cell] == 0 && g.notes[peer] == 0, "satirinda duran rakamin notu geri geldi");
    game_free(&g);
}

static int digitsEqual(const int *puzzle, const char *expected) {
    for (int i = 0; i < 81; i++) if (puzzle[i] != expected[i] - '0') return 0;
    return 1;
}

static void seedTests(void) {
    static Sudoku seeded;
    int puzzle[81];
    sudoku_init(&seeded, 162088025);
    sudoku_generate(&seeded, 1, puzzle);
    check(digitsEqual(puzzle, "000020006000004700680100009004070068003000900250040100300002087007400000100030000") && seeded.rating == 10, "tohumlu uretim (Orta) beklenen bulmaca degil");
    sudoku_seed(&seeded, 162088027);
    sudoku_generate(&seeded, 3, puzzle);
    check(digitsEqual(puzzle, "300600480000320600091000002000060007009705800500040000900000310003096000018004006") && seeded.rating == 40, "tohumlu uretim (Uzman) beklenen bulmaca degil");
    printf("Tohumlu uretim testleri gecti\n");
}

static void registryTests(void) {
    int seen[SUDOKU_TECH_COUNT] = {0};
    for (int k = 0; k < SUDOKU_TECH_COUNT; k++) {
        int id = SUDOKU_TECH_ORDER[k];
        check(!seen[id], "teknik sirasinda tekrar");
        seen[id] = 1;
        if (k < 3) check(id == k, "ilk uc teknik yerinde degil");
        if (k > 3) {
            int prev = SUDOKU_TECH_ORDER[k - 1];
            check(SUDOKU_TECH_BASE[prev] < SUDOKU_TECH_BASE[id] || (SUDOKU_TECH_BASE[prev] == SUDOKU_TECH_BASE[id] && prev < id), "teknik sirasi dereceye gore degil");
        }
        check((SUDOKU_TECH_BASE[id] < SUDOKU_MASTER_RATING) == (k < SUDOKU_EXPERT_LIMIT), "uzman siniri yanlis");
    }
    check((int)(sizeof(LEVEL_NAMES) / sizeof(LEVEL_NAMES[0])) >= SUDOKU_LEVELS, "seviye adi eksik");
}

static int unitsOk(const Variant *v, const int *grid) {
    const VariantShape *s = &v->shape;
    for (int u = 0; u < s->unitCount; u++) {
        int m = 0;
        for (int k = 0; k < s->n; k++) m |= 1 << (grid[s->unitCells[u * 9 + k]] - 1);
        if (m != s->all) return 0;
    }
    for (int k = 0; k < s->cageCount; k++) {
        int m = 0, sum = 0;
        for (int i = 0; i < s->cageSize[k]; i++) {
            int d = grid[s->cageCells[k * 9 + i]];
            if ((m & (1 << (d - 1))) != 0) return 0;
            m |= 1 << (d - 1);
            sum += d;
        }
        if (sum != s->cageSum[k]) return 0;
    }
    return 1;
}

static Variant variantA;
static Variant variantB;

static void tinyTests(void) {
    check(variant_free_kind(VARIANT_KIND_MINI) && variant_free_kind(VARIANT_KIND_TINY), "mini varyantlar herkese acik degil");
    check(!variant_free_kind(VARIANT_KIND_KILLER) && !variant_free_kind(VARIANT_KIND_DIAGONAL), "killer ya da diagonal herkese acildi");
    Variant *v = &variantA;
    variant_init(v, VARIANT_KIND_TINY, 5);
    const VariantShape *s = &v->shape;
    check(s->n == 3 && s->size == 9 && s->all == 7 && s->unitCount == 6, "3x3 sekli");
    for (int u = 0; u < s->unitCount; u++) check(s->unitType[u] != VARIANT_UNIT_BOX, "3x3 seklinde kutu var");
    for (int c = 0; c < s->size; c++) check(s->peerCount[c] == 4, "3x3 esi dort degil");
    for (int level = 0; level < VARIANT_LEVELS; level++) {
        for (int seed = 1; seed <= 40; seed++) {
            variant_init(v, VARIANT_KIND_TINY, (uint32_t)(seed * 31 + level));
            int puzzle[81] = {0};
            variant_generate(v, level, puzzle);
            int clues = 0;
            for (int c = 0; c < 9; c++) {
                check(puzzle[c] >= 0 && puzzle[c] <= 3, "3x3 rakami 1-3 disinda");
                if (puzzle[c] != 0) clues++;
            }
            check(variant_count_solutions(v, puzzle, 2) == 1, "3x3 tek cozumlu degil");
            if (level == 0) check(clues == 6, "3x3 kolayda 6 veri yok");
            if (level == 1) check(clues == 4, "3x3 ortada 4 veri yok");
            if (level == 2) {
                check(clues >= 2 && clues <= 3, "3x3 zorda veri sayisi");
                for (int c = 0; c < 9; c++) {
                    if (puzzle[c] == 0) continue;
                    int d = puzzle[c];
                    puzzle[c] = 0;
                    check(variant_count_solutions(v, puzzle, 2) != 1, "3x3 zor bulmaca en kucuk degil");
                    puzzle[c] = d;
                }
            }
        }
    }
}

static void variantTests(void) {
    for (int kind = 0; kind < VARIANT_KINDS; kind++) {
        for (int level = 0; level < VARIANT_LEVELS; level++) {
            Variant *v = &variantA;
            variant_init(v, kind, (uint32_t)(1000 + level));
            int puzzle[81] = {0};
            variant_generate(v, level, puzzle);
            int size = v->shape.size;
            int solution[81] = {0};
            memcpy(solution, v->solution, sizeof(int) * (size_t)size);
            check(variant_count_solutions(v, puzzle, 2) == 1, "varyant tek cozumlu degil");
            check(memcmp(v->found, solution, sizeof(int) * (size_t)size) == 0, "varyant cozumu tam izgarayla eslesmiyor");
            check(unitsOk(v, solution), "varyant cozumu birim ya da kafes kuralini bozuyor");
            for (int c = 0; c < size; c++) if (puzzle[c] != 0) check(puzzle[c] == solution[c], "varyant verileni cozumle uyusmuyor");
            int again[81] = {0};
            variant_init(&variantB, kind, (uint32_t)(1000 + level));
            variant_generate(&variantB, level, again);
            check(memcmp(again, puzzle, sizeof(int) * (size_t)size) == 0, "ayni tohum farkli varyant bulmacasi");
        }
        Variant *v = &variantA;
        variant_init(v, kind, 77);
        int puzzle[81] = {0};
        variant_generate(v, 1, puzzle);
        int size = v->shape.size;
        int solution[81] = {0};
        memcpy(solution, v->solution, sizeof(int) * (size_t)size);
        Game g;
        game_init(&g);
        game_set_shape(&g, &v->shape);
        game_start(&g, puzzle, solution, 1);
        int ones = 0;
        for (int c = 0; c < size; c++) if (puzzle[c] == 1) ones++;
        check(game_remaining(&g, 1) == v->shape.n - ones, "varyant kalan sayisi");
        int cell = 0;
        while (puzzle[cell] != 0) cell++;
        int peer = -1;
        for (int k = 0; k < g.peerCount[cell] && peer < 0; k++) if (puzzle[g.peers[cell][k]] != 0) peer = g.peers[cell][k];
        game_select(&g, cell);
        check(game_enter(&g, puzzle[peer]) && game_conflict(&g, cell), "varyant cakismasi eslere gore degil");
        check(game_undo(&g), "varyant geri alma");
        check(!game_key(&g, v->shape.n + 1), "alan disi rakam kabul edildi");
        check(game_fill_notes(&g), "varyant notlari doldurulmadi");
        for (int c = 0; c < size; c++) if (g.value[c] == 0) check((g.notes[c] & sudoku_bit(solution[c])) != 0, "varyant notunda dogru rakam yok");
        for (int steps = 0; !g.solved && steps < 200; steps++) {
            check(game_hint_variant(&g, v), "varyant ipucu bulunamadi");
            check(game_hint_variant(&g, v), "varyant ipucu yerlestirmedi");
        }
        check(g.solved, "varyant ipucu yolu bulmacayi cozmedi");
        char *saved = game_encode(&g, 0);
        Game h;
        game_init(&h);
        game_set_shape(&h, &v->shape);
        check(game_decode(&h, saved) && memcmp(h.value, solution, sizeof(int) * (size_t)size) == 0, "varyant kaydi geri yuklenmedi");
        Game classic;
        game_init(&classic);
        if (size != 81) check(!game_decode(&classic, saved), "6x6 kaydi klasik oyuna yuklendi");
        game_free(&classic);
        game_free(&h);
        game_free(&g);
        free(saved);
    }
    tinyTests();
    printf("Varyant testleri gecti\n");
}

static int singlesLeft(const Game *g) {
    int empty = 0;
    for (int i = 0; i < g->size; i++) {
        if (g->value[i] != 0) {
            if (g->value[i] != g->solution[i]) return 0;
            continue;
        }
        int m = game_candidates(g, i);
        if (m == 0 || (m & (m - 1)) != 0) return 0;
        empty++;
    }
    return empty > 0;
}

static void finishWalk(Game *g, const char *what) {
    int before[81];
    int first = 1;
    for (int i = 0; i < g->size && !g->solved; i++) {
        if (g->value[i] != 0) continue;
        int expected = singlesLeft(g);
        check(game_finishable(g) == expected, what);
        if (expected) {
            if (first) {
                int wrong = g->solution[i] == g->n ? 1 : g->solution[i] + 1;
                game_select(g, i);
                check(game_enter(g, wrong) && !game_finishable(g), "yanlis rakam varken bitir cikti");
                check(game_undo(g) && game_finishable(g), "yanlis geri alininca bitir donmedi");
                game_select(g, GAME_NONE);
                first = 0;
            }
            memcpy(before, g->value, sizeof(before));
            int count = g->histCount;
            check(game_finish(g) && g->solved && g->histCount == count + 1 && memcmp(g->value, g->solution, sizeof(int) * (size_t)g->size) == 0, "bitir cozmedi");
            check(!game_finishable(g) && !game_finish(g), "cozulmus oyunda bitir cikti");
            g->solved = 0;
            check(game_undo(g) && memcmp(g->value, before, sizeof(before)) == 0, "bitir tek geri al ile donmedi");
            check(game_finish(g) && g->solved, "bitir ikinci kez cozmedi");
            return;
        }
        game_select(g, i);
        check(game_enter(g, g->solution[i]), "bitir yuruyusunde rakam girilmedi");
    }
    check(g->solved, "bitir yuruyusu bitmedi");
}

static void finishTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 1, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 1);
    check(!game_finishable(&g) && !game_finish(&g), "yeni oyunda bitir cikti");
    finishWalk(&g, "bitir kosulu tek aday sayimiyla uyusmuyor");
    game_restart(&g);
    g.limited = 1;
    int cell = firstEmpty(puzzle);
    int wrong = e->solution[cell] == 9 ? 1 : e->solution[cell] + 1;
    game_select(&g, cell);
    for (int k = 0; k < 3; k++) {
        game_enter(&g, wrong);
        if (g.value[cell] == 0) game_enter(&g, wrong);
    }
    check(game_lost(&g), "kaybetme kurulamadi");
    for (int i = 0; i < 81; i++) if (i != cell) g.value[i] = e->solution[i];
    check(!game_finishable(&g), "kaybedilen oyunda bitir cikti");
    game_free(&g);
}

static void redoTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 1, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 1);
    check(!game_can_redo(&g) && !game_redo(&g), "yeni oyunda ileri al var");
    int cells[3], k = 0;
    int states[4][81];
    memcpy(states[0], g.value, sizeof(states[0]));
    for (int i = 0; i < 81 && k < 3; i++) {
        if (puzzle[i] != 0) continue;
        cells[k] = i;
        game_select(&g, i);
        check(game_enter(&g, e->solution[i]), "ileri al testi rakam girilmedi");
        k++;
        memcpy(states[k], g.value, sizeof(states[k]));
    }
    check(!game_can_redo(&g), "hamleden sonra ileri al var");
    check(game_undo(&g) && game_undo(&g) && memcmp(g.value, states[1], sizeof(states[1])) == 0, "iki geri al yanlis");
    check(game_can_redo(&g) && g.redoCount == 2, "geri aldiktan sonra ileri al yok");
    check(game_redo(&g) && memcmp(g.value, states[2], sizeof(states[2])) == 0 && g.selected == cells[1], "ileri al ikinci hamleyi donmedi");
    check(game_redo(&g) && memcmp(g.value, states[3], sizeof(states[3])) == 0, "ileri al ucuncu hamleyi donmedi");
    check(!game_can_redo(&g) && !game_redo(&g), "yigin bitince ileri al var");
    check(game_undo(&g) && game_undo(&g) && game_undo(&g) && memcmp(g.value, states[0], sizeof(states[0])) == 0, "uc geri al yanlis");
    check(game_redo(&g) && game_redo(&g) && game_redo(&g) && memcmp(g.value, states[3], sizeof(states[3])) == 0 && g.histCount == 3, "uc ileri al yanlis");
    check(game_undo(&g) && game_can_redo(&g), "geri al ileri al acmadi");
    int other = -1;
    for (int i = 0; i < 81 && other < 0; i++) if (g.value[i] == 0 && i != cells[2]) other = i;
    game_select(&g, other);
    check(game_enter(&g, e->solution[other]) && !game_can_redo(&g), "yeni hamle ileri al yiginini silmedi");
    check(game_undo(&g) && game_can_redo(&g), "geri al ileri al acmadi");
    game_select(&g, other);
    check(game_paint(&g, 2) && !game_can_redo(&g), "boya ileri al yiginini silmedi");
    game_paint(&g, 2);
    int notesBefore[81], cornerBefore[81];
    memcpy(notesBefore, g.notes, sizeof(notesBefore));
    check(game_fill_notes(&g) && g.noteMode, "notlar dolmadi");
    int filled[81];
    memcpy(filled, g.notes, sizeof(filled));
    check(game_undo(&g) && memcmp(g.notes, notesBefore, sizeof(notesBefore)) == 0, "not doldurma geri alinmadi");
    g.noteMode = 0;
    check(game_redo(&g) && memcmp(g.notes, filled, sizeof(filled)) == 0 && g.noteMode && !g.cornerMode, "not doldurma ileri alinmadi");
    check(game_undo(&g) && memcmp(g.notes, notesBefore, sizeof(notesBefore)) == 0, "ileri alinan not doldurma geri alinmadi");
    g.noteMode = 0;
    check(game_redo(&g), "ikinci ileri al");
    memcpy(cornerBefore, g.notes, sizeof(cornerBefore));
    check(game_clear_notes(&g) && !game_can_redo(&g), "notlari temizle yigini silmedi");
    check(game_undo(&g) && memcmp(g.notes, cornerBefore, sizeof(cornerBefore)) == 0 && game_redo(&g), "notlari temizle ileri alinmadi");
    for (int i = 0; i < 81; i++) if (g.value[i] == 0) check(g.notes[i] == 0, "temizleme ileri alinca not kaldi");
    check(game_undo(&g), "temizleme geri alinmadi");
    char *saved = game_encode(&g, 0);
    Game h;
    game_init(&h);
    check(game_decode(&h, saved) && h.redoCount == 0 && !game_can_redo(&h), "ileri al kayda girdi");
    char *again = game_encode(&h, 0);
    check(strcmp(saved, again) == 0, "ileri al kayit bicimini degistirdi");
    free(saved);
    free(again);
    game_free(&h);
    check(game_can_redo(&g), "ileri al kayit sonrasi kayboldu");
    game_restart(&g);
    check(!game_can_redo(&g), "bastan baslayinca ileri al kaldi");
    int last = -1;
    for (int i = 0; i < 81; i++) {
        if (g.value[i] != 0) continue;
        if (last >= 0) {
            game_select(&g, last);
            game_enter(&g, e->solution[last]);
        }
        last = i;
    }
    game_select(&g, last);
    check(game_enter(&g, e->solution[last] == 9 ? 1 : e->solution[last] + 1) && game_undo(&g), "son kare yanlis girilip geri alinmadi");
    game_select(&g, last);
    check(game_enter(&g, e->solution[last]) && g.solved, "son kare cozmedi");
    game_free(&g);
    game_start(&g, puzzle, e->solution, 1);
    for (int i = 0; i < 81; i++) {
        if (g.value[i] != 0 || i == last) continue;
        game_select(&g, i);
        game_enter(&g, e->solution[i]);
    }
    game_select(&g, last);
    check(game_enter(&g, e->solution[last]) && g.solved, "son kare cozmedi");
    g.solved = 0;
    check(game_undo(&g) && !g.solved && game_redo(&g) && g.solved && !game_can_redo(&g), "son hamleyi ileri almak cozmedi");
    game_free(&g);
}

static void awakeTests(void) {
    check(AWAKE_IDLE_PAUSE_MS == 180000, "hareketsizlik siniri 3 dakika degil");
    int64_t start = 1000000;
    awake_input(start);
    check(!awake_expired(start), "girisle ayni anda sure dolmus");
    check(!awake_expired(start + AWAKE_IDLE_PAUSE_MS - 1), "sinirdan once sure dolmus");
    check(awake_expired(start + AWAKE_IDLE_PAUSE_MS), "sinirda sure dolmadi");
    awake_input(start + 120000);
    check(!awake_expired(start + AWAKE_IDLE_PAUSE_MS), "yeni giris sureyi yenilemedi");
    check(awake_expired(start + 120000 + AWAKE_IDLE_PAUSE_MS), "yeni giristen sonra sure dolmadi");
    awake_hold();
    awake_hold();
    awake_release();
    awake_release();
}

static void variantHalfTests(void) {
    for (int kind = 0; kind < VARIANT_KINDS; kind++) {
        Variant *v = &variantA;
        variant_init(v, kind, 91);
        int puzzle[81] = {0};
        variant_generate(v, 1, puzzle);
        Game g;
        game_init(&g);
        game_set_shape(&g, &v->shape);
        game_start(&g, puzzle, v->solution, 1);
        int cell = 0;
        while (puzzle[cell] != 0) cell++;
        game_select(&g, cell);
        check(game_enter(&g, v->solution[cell]), "varyant yarim oyuna rakam girilmedi");
        char *half = game_encode(&g, 0);
        check(game_half(half, 1, &v->shape) && !game_half(half, 2, &v->shape), "varyant yarim oyun tanimi yanlis");
        Game h;
        game_init(&h);
        check(!game_load_half(&h, "bozuk", 1, &v->shape) && !h.shaped && h.size == 81, "bozuk varyant kaydi sekli degistirdi");
        check(game_load_half(&h, half, 1, &v->shape) && h.size == v->shape.size && h.value[cell] == v->solution[cell] && h.histCount == 1, "varyant yarim oyun yuklenmedi");
        check(memcmp(h.given, puzzle, sizeof(int) * (size_t)h.size) == 0, "varyant yarim oyun verilenleri degisti");
        free(half);
        game_free(&g);
        game_free(&h);
    }
}

static void variantFinishTests(void) {
    for (int kind = 0; kind < VARIANT_KINDS; kind++) {
        Variant *v = &variantA;
        variant_init(v, kind, 91);
        int puzzle[81] = {0};
        variant_generate(v, 1, puzzle);
        Game g;
        game_init(&g);
        game_set_shape(&g, &v->shape);
        game_start(&g, puzzle, v->solution, 1);
        check(!game_finishable(&g), "varyant yeni oyunda bitir cikti");
        if (kind == VARIANT_KIND_TINY) {
            for (int c = 0; c < g.size; c++) {
                game_select(&g, c);
                if (g.value[c] == 0) game_enter(&g, v->solution[c]);
                check(g.solved || !game_finishable(&g), "3x3 oyunda bitir cikti");
            }
            check(g.solved, "3x3 dogru rakamlarla cozulmedi");
        } else finishWalk(&g, "varyant bitir kosulu tek aday sayimiyla uyusmuyor");
        game_restart(&g);
        int cell = 0;
        while (puzzle[cell] != 0) cell++;
        game_select(&g, cell);
        check(game_enter(&g, v->solution[cell]) && game_undo(&g) && game_redo(&g) && g.value[cell] == v->solution[cell], "varyant ileri al");
        game_free(&g);
    }
    printf("Bitir ve ileri al testleri gecti\n");
}

static Sudoku engine;

static void halfTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 2, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 2);
    g.showErrors = 0;
    g.limited = 1;
    int cell = firstEmpty(puzzle);
    game_select(&g, cell);
    check(game_enter(&g, e->solution[cell]), "yarim oyuna rakam girilmedi");
    g.elapsed = 5000;
    char *half = game_encode(&g, 0);
    check(game_half(half, 2, NULL) && !game_half(half, 1, NULL) && !game_half(NULL, 2, NULL) && !game_half("", 2, NULL) && !game_half("bozuk", 2, NULL), "yarim oyun tanimi yanlis");
    Game h;
    game_init(&h);
    h.showErrors = 1;
    h.limited = 0;
    check(game_load_half(&h, half, 2, NULL) && h.active && h.level == 2 && h.value[cell] == e->solution[cell] && h.elapsed == 5000, "yarim oyun yuklenmedi");
    check(h.showErrors && !h.limited, "yarim oyun ayarlari ezdi");
    int before[81];
    memcpy(before, h.value, sizeof(before));
    check(!game_load_half(&h, half, 3, NULL) && !game_load_half(&h, "bozuk", 2, NULL) && h.active && memcmp(before, h.value, sizeof(before)) == 0, "gecersiz yarim oyun mevcut oyunu bozdu");
    for (int i = 0; i < 81; i++) if (g.value[i] == 0) {
        game_select(&g, i);
        game_enter(&g, e->solution[i]);
    }
    char *solved = game_encode(&g, 0);
    check(g.solved && !game_half(solved, 2, NULL), "cozulen oyun yarim sayildi");
    Game lost;
    game_init(&lost);
    game_start(&lost, puzzle, e->solution, 2);
    lost.limited = 1;
    for (int k = 0; k < GAME_MISTAKES; k++) {
        int c = GAME_NONE;
        for (int i = 0; i < 81 && c < 0; i++) if (lost.value[i] == 0) c = i;
        game_select(&lost, c);
        game_enter(&lost, e->solution[c] == 9 ? 1 : e->solution[c] + 1);
        if (!game_lost(&lost)) game_erase(&lost);
    }
    char *lostText = game_encode(&lost, 0);
    check(game_lost(&lost) && !game_half(lostText, 2, NULL), "kaybedilen oyun yarim sayildi");
    Game idle;
    game_init(&idle);
    char *idleText = game_encode(&idle, 0);
    check(!game_half(idleText, 0, NULL), "oyunsuz kayit yarim sayildi");
    free(half);
    free(solved);
    free(lostText);
    free(idleText);
    game_free(&g);
    game_free(&h);
    game_free(&lost);
    game_free(&idle);
}

static void assistTests(Sudoku *e) {
    int puzzle[81];
    sudoku_generate(e, 2, puzzle);
    Game g;
    game_init(&g);
    game_start(&g, puzzle, e->solution, 2);
    g.limited = 1;
    check(!g.assisted, "yeni oyun ipuclu basladi");
    int cell = firstEmpty(puzzle);
    game_select(&g, cell);
    int wrong = e->solution[cell] == 9 ? 1 : e->solution[cell] + 1;
    check(game_enter(&g, wrong) && game_undo(&g) && !g.assisted, "hamle ve geri al ipucu sayildi");
    check(game_fill_notes(&g) && !g.assisted, "not doldurma ipucu sayildi");
    char *clean = game_encode(&g, 0);
    Game h;
    game_init(&h);
    check(game_decode(&h, clean) && h.active && !h.assisted && h.limited, "ipucusuz kayit okunmadi");
    check(game_hint(&g, e) && g.assisted, "ipucu isaretlenmedi");
    g.mistakes = 1;
    char *aided = game_encode(&g, 0);
    char *again = NULL;
    check(game_decode(&h, aided) && h.assisted && h.limited && h.mistakes == 1 && strcmp(aided, again = game_encode(&h, 0)) == 0, "ipucu isareti kayittan donmedi");
    char *old = strdup(aided);
    *strrchr(old, '|') = 0;
    *strrchr(old, '|') = 0;
    Game legacy;
    game_init(&legacy);
    check(game_decode(&legacy, old) && legacy.active && !legacy.assisted && legacy.limited && legacy.mistakes == 1, "ipucu alansiz eski kayit okunmadi");
    game_restart(&g);
    check(g.assisted, "bastan baslatma ipucu isaretini sildi");
    check(game_half(aided, 2, NULL), "ipuclu yarim oyun taninmadi");
    Game half;
    game_init(&half);
    check(game_load_half(&half, aided, 2, NULL) && half.assisted, "yarim oyun ipucu isaretini kaybetti");
    game_start(&g, puzzle, e->solution, 2);
    check(!g.assisted, "yeni oyun ipucu isaretini tasidi");
    Game wrongHint;
    game_init(&wrongHint);
    game_start(&wrongHint, puzzle, e->solution, 2);
    game_select(&wrongHint, cell);
    check(game_enter(&wrongHint, wrong) && game_hint(&wrongHint, e) && wrongHint.hintKind == HINT_WRONG && wrongHint.assisted, "yanlis gosteren ipucu isaretlenmedi");
    Game idle;
    game_init(&idle);
    idle.limited = 1;
    idle.assisted = 1;
    char *idleText = game_encode(&idle, 0);
    Game idleCopy;
    game_init(&idleCopy);
    check(game_decode(&idleCopy, idleText) && !idleCopy.active && idleCopy.limited, "oyunsuz kayitta hata hakki yeni alanla kayboldu");
    free(clean);
    free(aided);
    free(again);
    free(old);
    free(idleText);
    game_free(&g);
    game_free(&h);
    game_free(&legacy);
    game_free(&half);
    game_free(&wrongHint);
    game_free(&idle);
    game_free(&idleCopy);
}

static char *explainRaw(void) {
    char *raw = malloc(EXPLAIN_RAW + 1);
    z_stream z;
    memset(&z, 0, sizeof(z));
    inflateInit2(&z, -15);
    z.next_in = (unsigned char *)EXPLAIN_PACK;
    z.avail_in = sizeof(EXPLAIN_PACK);
    z.next_out = (unsigned char *)raw;
    z.avail_out = EXPLAIN_RAW;
    int done = inflate(&z, Z_FINISH) == Z_STREAM_END && z.total_out == EXPLAIN_RAW;
    inflateEnd(&z);
    raw[EXPLAIN_RAW] = 0;
    check(done, "aciklama metni acilmadi");
    return raw;
}

static void digitsOf(const char *text, int *out) {
    for (int i = 0; i < 81; i++) out[i] = text[i] - '0';
}

static int lineClean(const char *line) {
    return !strchr(line, '{') && !strstr(line, "undefined") && !strstr(line, "NaN");
}

static void explainTests(void) {
    char *raw = explainRaw();
    int examples = (int)(sizeof(EXPLAIN_EXAMPLES) / sizeof(EXPLAIN_EXAMPLES[0]));
    Explainer en;
    memset(&en, 0, sizeof(en));
    check(explain_language(&en, raw, EXPLAIN_RAW, "en"), "ingilizce aciklama yok");
    int sectionsSeen = 0, langs = 0;
    int counts[64];
    int techs[64][64];
    for (int i = 0; i < examples; i++) {
        int values[81], given[81], solution[81];
        digitsOf(EXPLAIN_EXAMPLES[i].values, values);
        digitsOf(EXPLAIN_EXAMPLES[i].given, given);
        digitsOf(EXPLAIN_EXAMPLES[i].solution, solution);
        int n = explain_hint(&en, values, given);
        counts[i] = n;
        check(n > 0, EXPLAIN_EXAMPLES[i].name);
        if (n == 0) continue;
        sectionsSeen += n;
        int found = 0, worded = !EXPLAIN_EXAMPLES[i].word[0];
        for (int k = 0; k < n && k < 64; k++) {
            const ExplainSection *s = &en.sections[k];
            techs[i][k] = s->tech;
            check(s->count > 0, "aciklama bolumu bos");
            int keys = 0, crossed = 0;
            for (int c = 0; c < 81; c++) {
                keys += s->key[c];
                if (s->elim[c]) crossed++;
                check((s->elim[c] & ~(s->tech ? s->cands[c] : sudoku_candidates(values, c))) == 0, "aciklama olmayan adayi ciziyor");
            }
            if (s->tech > 0) check(keys > 0, "aciklama bolumunde anahtar kare yok");
            if (s->tech > 0) check(crossed > 0, "eleme bolumunde cizik yok");
            for (int l = 0; l < s->count; l++) {
                const char *line = en.lines[s->first + l];
                check(lineClean(line), "aciklama satirinda bos yer tutucu");
                if (s->tech == EXPLAIN_EXAMPLES[i].tech && EXPLAIN_EXAMPLES[i].word[0] && strstr(line, EXPLAIN_EXAMPLES[i].word)) worded = 1;
            }
            if (s->tech == EXPLAIN_EXAMPLES[i].tech) found = 1;
        }
        check(found, "ornegin teknigi aciklamada yok");
        check(worded, "ornegin teknik adi aciklamada yok");
        const ExplainSection *last = &en.sections[n - 1];
        check(last->tech == 0 && last->cell >= 0 && values[last->cell] == 0, "son bolum yerlestirme degil");
        check(last->cell >= 0 && solution[last->cell] == last->digit, "aciklama yanlis rakam yerlestiriyor");
        Sudoku *fresh = malloc(sizeof(Sudoku));
        sudoku_init(fresh, 0);
        check(sudoku_hint(fresh, values, given), "ipucu bulunamadi");
        check(fresh->stepCell == last->cell && fresh->stepDigit == last->digit, "aciklama ipucuyla ayni kareyi gostermiyor");
        check(memcmp(fresh->hintCross, last->elim, sizeof(fresh->hintCross)) == 0, "aciklama ipucuyla ayni cizikleri gostermiyor");
        check(!en.engine->tracing, "aciklama izlemeyi acik birakti");
        check(sudoku_hint(en.engine, values, given) && en.engine->stepCell == fresh->stepCell && memcmp(fresh->hintCross, en.engine->hintCross, sizeof(fresh->hintCross)) == 0, "aciklamadan sonra ipucu degisti");
        free(fresh);
    }
    for (const char *p = raw; p; p = strchr(p + 1, '\x1e')) {
        const char *code = *p == '\x1e' ? p + 1 : p;
        char name[16];
        int len = 0;
        while (code[len] && code[len] != '\n' && len < 15) { name[len] = code[len]; len++; }
        name[len] = 0;
        if (!len) continue;
        langs++;
        Explainer e;
        memset(&e, 0, sizeof(e));
        check(explain_language(&e, raw, EXPLAIN_RAW, name), "dil acilmadi");
        for (int i = 0; i < examples; i++) {
            int values[81], given[81];
            digitsOf(EXPLAIN_EXAMPLES[i].values, values);
            digitsOf(EXPLAIN_EXAMPLES[i].given, given);
            int n = explain_hint(&e, values, given);
            check(n == counts[i], "dilde bolum sayisi farkli");
            for (int k = 0; k < n && k < 64; k++) check(e.sections[k].tech == techs[i][k], "dilde teknik sirasi farkli");
            for (int l = 0; l < e.lineCount; l++) check(lineClean(e.lines[l]), "dilde aciklama satirinda bos yer tutucu");
        }
        explain_free(&e);
    }
    Explainer missing;
    memset(&missing, 0, sizeof(missing));
    check(explain_language(&missing, raw, EXPLAIN_RAW, "xx") && strcmp(missing.x[0], en.x[0]) == 0, "bilinmeyen dil ingilizceye dusmedi");
    explain_free(&missing);
    printf("Aciklama: %d ornek, %d bolum, %d dil\n", examples, sectionsSeen, langs);
    explain_free(&en);
    free(raw);
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 100;
    sudoku_init(&engine, 20260929);
    registryTests();
    seedTests();
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        double start = nowMs();
        int clues = 0;
        int techniques[SUDOKU_TECH_COUNT] = {0};
        for (int i = 0; i < n; i++) {
            int puzzle[81];
            sudoku_generate(&engine, level, puzzle);
            int solution[81];
            memcpy(solution, engine.solution, sizeof(solution));
            check(sudoku_count_solutions(&engine, puzzle, 2) == 1, "tek cozum yok");
            check(memcmp(engine.found, solution, sizeof(solution)) == 0, "cozum tam izgarayla eslesmiyor");
            int r = verifiedRate(&engine, puzzle, solution);
            check(sudoku_rate(&engine, puzzle) == r, "derece tekrarinda farkli");
            int order = engine.rateOrder;
            int levelOk = level < 2 ? r == SUDOKU_TECH_BASE[0] : level == 2 ? order >= 1 && order <= 2
                : level == 3 ? order >= 3 && r < SUDOKU_MASTER_RATING : r >= SUDOKU_MASTER_RATING && engine.rateHard >= SUDOKU_MASTER_STEPS;
            check(levelOk, "seviye derecesi yanlis");
            techniques[engine.rateTech]++;
            clues += count(puzzle);
            hintWalk(&engine, puzzle, solution);
        }
        double ms = nowMs() - start;
        printf("%-6s %4d bulmaca, ort ipucu %.1f, %5.1f ms/bulmaca, teknik dagilimi [", LEVEL_NAMES[level], n, clues / (double)n, ms / n);
        for (int k = 0; k < SUDOKU_TECH_COUNT; k++) printf(k ? ", %d" : "%d", techniques[k]);
        printf("]\n");
    }
    gameTests(&engine);
    mistakeTests(&engine);
    halfTests(&engine);
    eraseTests(&engine);
    stickyTests(&engine);
    cornerTests(&engine);
    variantTests();
    variantHalfTests();
    finishTests(&engine);
    redoTests(&engine);
    variantFinishTests();
    awakeTests();
    assistTests(&engine);
    explainTests();
    printf("%s\n", failures == 0 ? "TAMAM" : "HATA");
    return failures == 0 ? 0 : 1;
}
