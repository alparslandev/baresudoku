#include "BoardView.h"

static const uint32_t PALETTE_LIGHT[7] = {0, 0xFFF1D854, 0xFF85DF99, 0xFF79D2FE, 0xFFFFB9CB, 0xFFFFC295, 0xFFC2B9FF};
static const uint32_t PALETTE_DARK[7] = {0, 0xFF524703, 0xFF085123, 0xFF004A6D, 0xFF712849, 0xFF703505, 0xFF49317A};
static const uint32_t THEME_LIGHT[THEMES][4] = {{0xFF1A73E8, 0xFFD2E3FC, 0xFFAECBFA, 0xFFEEF3FC}, {0xFF188038, 0xFFCEEAD6, 0xFFA8DAB5, 0xFFEEF7F0},
    {0xFF8430CE, 0xFFE9D2FD, 0xFFD7AEFB, 0xFFF6EEFC}, {0xFF00796B, 0xFFC8EBE7, 0xFF9ED9D1, 0xFFEDF7F6}, {0xFF8A4B14, 0xFFE3CC9C, 0xFFD4B47A, 0xFFEADCBD},
    {0xFF7FA6FF, 0xFF253559, 0xFF344B80, 0xFF17223B}, {0xFF5A6B1F, 0xFFCCD8AD, 0xFFB2C487, 0xFFDFE5CF}, {0xFFA53A6C, 0xFFEFC8D6, 0xFFE3A5BD, 0xFFF4DFE6}};
static const uint32_t THEME_DARK[THEMES][4] = {{0xFF8AB4F8, 0xFF2B3A55, 0xFF3B5A8A, 0xFF1E2430}, {0xFF81C995, 0xFF24402E, 0xFF2F5E3F, 0xFF1C2620},
    {0xFFC58AF9, 0xFF3A2B55, 0xFF553B8A, 0xFF241E30}, {0xFF6FD3C6, 0xFF1F4541, 0xFF2A615B, 0xFF1A2726}, {0xFF8A4B14, 0xFFE3CC9C, 0xFFD4B47A, 0xFFEADCBD},
    {0xFF7FA6FF, 0xFF253559, 0xFF344B80, 0xFF17223B}, {0xFF5A6B1F, 0xFFCCD8AD, 0xFFB2C487, 0xFFDFE5CF}, {0xFFA53A6C, 0xFFEFC8D6, 0xFFE3A5BD, 0xFFF4DFE6}};
static const uint32_t ACCENT_HC_LIGHT[THEMES] = {0xFF1353A7, 0xFF13662D, 0xFF6C27A9, 0xFF006358, 0xFF6B3609, 0xFFB9CCFF, 0xFF3F4C12, 0xFF7A2550};
static const uint32_t ACCENT_HC_DARK[THEMES] = {0xFFB9D2FB, 0xFF9ED5AD, 0xFFD4A7FA, 0xFF8FDDD3, 0xFF6B3609, 0xFFB9CCFF, 0xFF3F4C12, 0xFF7A2550};
static const uint32_t PALETTE_PAPER[7] = {0, 0xFFEAC95F, 0xFF96D197, 0xFF82C9FA, 0xFFFFA8C2, 0xFFFEB684, 0xFFC6B5FE};
static const uint32_t PALETTE_OLIVE[7] = {0, 0xFFE6CC63, 0xFF9FCF8F, 0xFF8CC6E6, 0xFFF2AEBB, 0xFFF5B98A, 0xFFC3B6EA};
static const uint32_t PALETTE_PINK[7] = {0, 0xFFECD06A, 0xFF9FD6A3, 0xFF8EC8F2, 0xFFF6A3BD, 0xFFFBB98F, 0xFFC9B4F5};
static const uint32_t PAPER_BG = 0xFFF3E9D2;
static const uint32_t FULL_BG[4] = {PAPER_BG, 0xFF101A2E, 0xFFE8ECDC, 0xFFF9E9EE};
static const float ENTERED_SHADE = 0.2f;

int theme;

static uint32_t shadeToward(uint32_t color, uint32_t target, float amount) {
    uint32_t out = 0xFF000000;
    for (int shift = 0; shift <= 16; shift += 8) {
        float from = (color >> shift) & 255, to = (target >> shift) & 255;
        out |= (uint32_t)lroundf(from + (to - from) * amount) << shift;
    }
    return out;
}

BOOL themeOpen(int k) {
    return supporter || k == 0 || k == PAPER;
}

int activeTheme(void) {
    return themeOpen(theme) ? theme : 0;
}

@implementation BoardView (Theme)

- (void)applyTheme {
    int active = activeTheme();
    BOOL paper = active == PAPER;
    int forced = active == NAVY ? 2 : active >= PAPER ? 1 : 0;
    if (forced != forcedStyle && self.window) {
        forcedStyle = forced;
        self.window.overrideUserInterfaceStyle = forced == 2 ? UIUserInterfaceStyleDark : forced == 1 ? UIUserInterfaceStyleLight : UIUserInterfaceStyleUnspecified;
    }
    dark = active == NAVY || (active < PAPER && self.traitCollection.userInterfaceStyle == UIUserInterfaceStyleDark);
    if (dark) {
        cBg = rgb(0xFF121212); cLine = rgb(0xFF3A3A3A); cThick = rgb(0xFFB0B0B0); cGiven = rgb(0xFFF0F0F0);
        cWrong = rgb(0xFFF28B82); cNote = rgb(0xFFA0A0A0); cKey = rgb(0xFF1F1F1F); cKeyText = rgb(0xFFF0F0F0);
        cMuted = rgb(0xFF707070); cPanel = rgb(0xFF1F1F1F); cDim = rgb(0x99000000); cCorner = rgb(0xFFFFAB70); cDiag = rgb(0xFF211D2B);
    } else {
        cBg = rgb(0xFFFFFFFF); cLine = rgb(0xFFD0D0D0); cThick = rgb(0xFF303030); cGiven = rgb(0xFF202124);
        cWrong = rgb(0xFFD93025); cNote = rgb(0xFF5F6368); cKey = rgb(0xFFF1F3F4); cKeyText = rgb(0xFF202124);
        cMuted = rgb(0xFF9AA0A6); cPanel = rgb(0xFFFFFFFF); cDim = rgb(0x66000000); cCorner = rgb(0xFFC2410C); cDiag = rgb(0xFFF3F0FB);
    }
    if (paper) {
        cBg = rgb(PAPER_BG); cLine = rgb(0xFFCDBC99); cThick = rgb(0xFF3E3426); cGiven = rgb(0xFF2A2219);
        cWrong = rgb(0xFFB3261E); cNote = rgb(0xFF6A5D4D); cKey = rgb(0xFFE8DCC0); cKeyText = rgb(0xFF2A2219);
        cMuted = rgb(0xFF9C8E76); cPanel = rgb(0xFFF8F1E2); cCorner = rgb(0xFFA33B0A); cDiag = rgb(0xFFECE0C4);
    } else if (active == NAVY) {
        cBg = rgb(FULL_BG[1]); cLine = rgb(0xFF2A3756); cThick = rgb(0xFFC3CCE0); cGiven = cKeyText = rgb(0xFFE8EDF7);
        cWrong = rgb(0xFFFF8A80); cNote = cMuted = rgb(0xFF97A3BB); cKey = cPanel = rgb(0xFF1B2741); cDiag = rgb(0xFF1E2A47);
    } else if (active == OLIVE) {
        cBg = rgb(FULL_BG[2]); cLine = rgb(0xFFBCC6A6); cThick = rgb(0xFF2F3826); cGiven = cKeyText = rgb(0xFF1F2617);
        cWrong = rgb(0xFFB3261E); cNote = rgb(0xFF5C6650); cKey = rgb(0xFFDBE1CB); cMuted = rgb(0xFF8A937C);
        cPanel = rgb(0xFFF2F5EA); cCorner = rgb(0xFF9A3A0A); cDiag = rgb(0xFFDDE3CB);
    } else if (active == PINK) {
        cBg = rgb(FULL_BG[3]); cLine = rgb(0xFFE0BCCB); cThick = rgb(0xFF3F2A33); cGiven = cKeyText = rgb(0xFF2D1C23);
        cWrong = rgb(0xFFC62828); cNote = rgb(0xFF765A65); cKey = rgb(0xFFF1D9E1); cMuted = rgb(0xFFA38893);
        cPanel = rgb(0xFFFDF3F6); cCorner = rgb(0xFFA33B0A); cDiag = rgb(0xFFF3DCE4);
    }
    int toneIndex = active;
    const uint32_t *tone = dark ? THEME_DARK[toneIndex] : THEME_LIGHT[toneIndex];
    cAccent = rgb(tone[0]);
    cEntered = rgb(shadeToward(tone[0], dark ? 0xFFFFFFFF : 0xFF000000, ENTERED_SHADE));
    highContrast = self.traitCollection.accessibilityContrast == UIAccessibilityContrastHigh;
    if (highContrast && dark) {
        cLine = rgb(0xFF636363); cThick = rgb(0xFFE0E0E0); cGiven = cKeyText = rgb(0xFFFFFFFF);
        cWrong = rgb(0xFFF8C4BF); cNote = rgb(0xFFD0D0D0); cMuted = rgb(0xFFB2B2B2); cCorner = rgb(0xFFFFC49B);
        cEntered = cAccent = rgb(ACCENT_HC_DARK[toneIndex]);
    } else if (highContrast) {
        cLine = rgb(0xFF929292); cThick = rgb(0xFF000000); cGiven = cKeyText = rgb(0xFF000000);
        cWrong = rgb(0xFF942119); cNote = rgb(0xFF4B4E52); cMuted = rgb(0xFF5B5E62); cCorner = rgb(0xFF8A2E09);
        cEntered = cAccent = rgb(ACCENT_HC_LIGHT[toneIndex]);
    }
    cSame = rgb(tone[1]);
    cSelected = rgb(tone[2]);
    cUnit = rgb(tone[3]);
    for (int k = 1; k <= GAME_COLORS; k++) palette[k] = rgb(dark ? PALETTE_DARK[k] : paper ? PALETTE_PAPER[k] : active == OLIVE ? PALETTE_OLIVE[k] : active == PINK ? PALETTE_PINK[k] : PALETTE_LIGHT[k]);
    self.backgroundColor = cBg;
}

- (int)themeCount {
    return supporter ? THEMES : 2;
}

- (int)themeAt:(int)slot {
    return supporter || slot == 0 ? slot : PAPER;
}

- (CGFloat)themeUnit:(CGRect)row {
    CGFloat h = row.size.height;
    return MIN(h, (row.size.width - h * 0.1) / (THEMES + 2.2));
}

- (CGRect)themeRect:(int)item inRow:(CGRect)row {
    CGFloat h = row.size.height, right = CGRectGetMaxX(row) - h * 0.1, unit = [self themeUnit:row];
    int n = [self themeCount];
    if (item == 0) return CGRectMake(row.origin.x, row.origin.y, right - n * unit - row.origin.x, h);
    return CGRectMake(right - (n - item + 1) * unit, row.origin.y, unit, h);
}

- (UIColor *)themeAccent:(int)k {
    if (highContrast) return rgb((dark ? ACCENT_HC_DARK : ACCENT_HC_LIGHT)[k]);
    return rgb((dark ? THEME_DARK : THEME_LIGHT)[k][0]);
}

- (void)drawThemeRow:(CGRect)row {
    CGFloat h = row.size.height, inset = h * 0.08;
    fillRect(row.origin.x, row.origin.y + inset, CGRectGetMaxX(row), CGRectGetMaxY(row) - inset, cKey, h * 0.25);
    CGRect label = [self themeRect:0 inRow:row];
    NSString *name = [text[S_THEME] stringByAppendingString:@":"];
    drawText(name, CGRectGetMidX(label), CGRectGetMidY(label), fit(name, h * 0.4, label.size.width * 0.9), cKeyText, 0);
    CGFloat unit = [self themeUnit:row], dot = unit * 0.28;
    for (int slot = 0; slot < [self themeCount]; slot++) {
        int k = [self themeAt:slot];
        CGRect r = [self themeRect:slot + 1 inRow:row];
        CGFloat x = CGRectGetMidX(r), y = CGRectGetMidY(r);
        if (k == activeTheme()) {
            CGFloat ring = dot + unit * 0.1;
            fillRect(x - ring, y - ring, x + ring, y + ring, cKeyText, ring);
            ring -= unit * 0.045;
            fillRect(x - ring, y - ring, x + ring, y + ring, cKey, ring);
        }
        fillRect(x - dot, y - dot, x + dot, y + dot, [self themeAccent:k], dot);
        if (k >= PAPER) fillRect(x - dot * 0.72, y - dot * 0.72, x + dot * 0.72, y + dot * 0.72, rgb(FULL_BG[k - PAPER]), dot * 0.72);
    }
}

- (void)setTheme:(int)value {
    theme = value;
    [[NSUserDefaults standardUserDefaults] setInteger:theme forKey:@"th"];
    [self applyTheme];
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
}

@end
