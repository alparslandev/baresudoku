#include "app.h"

int theme;
bool dark, highContrast;
int forcedDark = -1;
uint32_t cBg, cLine, cThick, cGiven, cEntered, cWrong, cNote, cUnit, cSame, cSelected, cKey, cKeyText, cMuted, cPanel, cDim, cAccent, cCorner, cDiag;
uint32_t palette[7];

static bool systemDark() {
    DWORD value = 1, size = sizeof value;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &value, &size) != ERROR_SUCCESS) return false;
    return value == 0;
}

static bool systemHighContrast() {
    HIGHCONTRASTW hc;
    hc.cbSize = sizeof hc;
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

void applyTitleBar() {
    if (!window) return;
    BOOL value = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(window, 20, &value, sizeof value);
}

bool themeOpen(int k) {
    return supporter || k == 0 || k == PAPER;
}

int activeTheme() {
    return themeOpen(theme) ? theme : 0;
}

void applyTheme() {
    int active = activeTheme();
    bool paper = active == PAPER;
    dark = active == NAVY || (active < PAPER && (forcedDark >= 0 ? forcedDark == 1 : systemDark()));
    if (dark) {
        cBg = 0xFF121212; cLine = 0xFF3A3A3A; cThick = 0xFFB0B0B0; cGiven = 0xFFF0F0F0;
        cWrong = 0xFFF28B82; cNote = 0xFFA0A0A0; cKey = 0xFF1F1F1F; cKeyText = 0xFFF0F0F0;
        cMuted = 0xFF707070; cPanel = 0xFF1F1F1F; cDim = 0x99000000; cCorner = 0xFFFFAB70; cDiag = 0xFF211D2B;
    } else {
        cBg = 0xFFFFFFFF; cLine = 0xFFD0D0D0; cThick = 0xFF303030; cGiven = 0xFF202124;
        cWrong = 0xFFD93025; cNote = 0xFF5F6368; cKey = 0xFFF1F3F4; cKeyText = 0xFF202124;
        cMuted = 0xFF9AA0A6; cPanel = 0xFFFFFFFF; cDim = 0x66000000; cCorner = 0xFFC2410C; cDiag = 0xFFF3F0FB;
    }
    if (paper) {
        cBg = PAPER_BG; cLine = 0xFFCDBC99; cThick = 0xFF3E3426; cGiven = 0xFF2A2219;
        cWrong = 0xFFB3261E; cNote = 0xFF6A5D4D; cKey = 0xFFE8DCC0; cKeyText = 0xFF2A2219;
        cMuted = 0xFF9C8E76; cPanel = 0xFFF8F1E2; cCorner = 0xFFA33B0A; cDiag = 0xFFECE0C4;
    } else if (active == NAVY) {
        cBg = FULL_BG[1]; cLine = 0xFF2A3756; cThick = 0xFFC3CCE0; cGiven = cKeyText = 0xFFE8EDF7;
        cWrong = 0xFFFF8A80; cNote = cMuted = 0xFF97A3BB; cKey = cPanel = 0xFF1B2741; cDiag = 0xFF1E2A47;
    } else if (active == OLIVE) {
        cBg = FULL_BG[2]; cLine = 0xFFBCC6A6; cThick = 0xFF2F3826; cGiven = cKeyText = 0xFF1F2617;
        cWrong = 0xFFB3261E; cNote = 0xFF5C6650; cKey = 0xFFDBE1CB; cMuted = 0xFF8A937C;
        cPanel = 0xFFF2F5EA; cCorner = 0xFF9A3A0A; cDiag = 0xFFDDE3CB;
    } else if (active == PINK) {
        cBg = FULL_BG[3]; cLine = 0xFFE0BCCB; cThick = 0xFF3F2A33; cGiven = cKeyText = 0xFF2D1C23;
        cWrong = 0xFFC62828; cNote = 0xFF765A65; cKey = 0xFFF1D9E1; cMuted = 0xFFA38893;
        cPanel = 0xFFFDF3F6; cCorner = 0xFFA33B0A; cDiag = 0xFFF3DCE4;
    }
    const uint32_t *tone = dark ? THEME_DARK[active] : THEME_LIGHT[active];
    cAccent = tone[0];
    cEntered = shadeToward(tone[0], dark ? 0xFFFFFFFF : 0xFF000000, ENTERED_SHADE);
    highContrast = forcedDark < 0 && systemHighContrast();
    if (highContrast && dark) {
        cLine = 0xFF636363; cThick = 0xFFE0E0E0; cGiven = cKeyText = 0xFFFFFFFF;
        cWrong = 0xFFF8C4BF; cNote = 0xFFD0D0D0; cMuted = 0xFFB2B2B2; cCorner = 0xFFFFC49B;
        cEntered = cAccent = ACCENT_HC_DARK[active];
    } else if (highContrast) {
        cLine = 0xFF929292; cThick = 0xFF000000; cGiven = cKeyText = 0xFF000000;
        cWrong = 0xFF942119; cNote = 0xFF4B4E52; cMuted = 0xFF5B5E62; cCorner = 0xFF8A2E09;
        cEntered = cAccent = ACCENT_HC_LIGHT[active];
    }
    cSame = tone[1];
    cSelected = tone[2];
    cUnit = tone[3];
    for (int k = 1; k <= GAME_COLORS; k++) palette[k] = dark ? PALETTE_DARK[k] : paper ? PALETTE_PAPER[k] : active == OLIVE ? PALETTE_OLIVE[k] : active == PINK ? PALETTE_PINK[k] : PALETTE_LIGHT[k];
    applyTitleBar();
}

uint32_t themeAccent(int k) {
    if (highContrast) return (dark ? ACCENT_HC_DARK : ACCENT_HC_LIGHT)[k];
    return (dark ? THEME_DARK : THEME_LIGHT)[k][0];
}

void setTheme(int value) {
    theme = value;
    prefSetInt("th", theme);
    applyTheme();
    invalidate();
}
