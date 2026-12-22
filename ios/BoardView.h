#ifndef BOARD_VIEW_H
#define BOARD_VIEW_H

#import <UIKit/UIKit.h>
#include "Sudoku.h"
#include "Game.h"
#include "Variant.h"

#pragma GCC visibility push(hidden)

enum { THEMES = 8, PAPER = 4, NAVY = 5, OLIVE = 6, PINK = 7, TIPS = 3 };
enum { PAGE_MAIN, PAGE_LEVELS, PAGE_SETTINGS };
enum { MENU_SETTINGS = 421, MENU_BACK = 422, MENU_NEW = 423, MENU_BOARD = 424, MENU_CLASSIC = 425, MENU_PERKS = 426,
    MENU_TIP = 442, MENU_RESTORE = 445, MENU_STATUS = 447, MENU_BUY = 448 };
enum { S_UNDO = 4, S_ERASE, S_NOTE, S_FILL, S_HINT, S_NEW, S_ERRORS, S_ON, S_OFF, S_CANCEL, S_SOLVED, S_PREPARING,
    S_WRONG, S_NAKED, S_ROW, S_COL, S_BOX, S_AGAIN, S_TECH, S_TITLE = 28, S_RESTART = 29, S_ROWLABEL = 30, S_COLLABEL = 31, S_LEFT = 32, S_TECH_EXTRA = 33,
    S_MASTER = S_TECH_EXTRA + SUDOKU_TECH_COUNT - 7, S_DAILY, S_SHARE, S_PLAY, S_STATS, S_PLAYED, S_BEST, S_AVERAGE, S_STREAK,
    S_EXPLAIN, S_TIMER, S_COLOR, S_CORNER, S_RATE, S_SUPPORT_PERKS, S_BECOME,
    S_TIP, S_RESTORE, S_THANKS, S_STORE_WAIT, S_STORE_FAIL, S_STORE_OFF, S_NOTHING, S_THEME, S_THEME_NAME,
    S_PREV_DAY = S_THEME_NAME + THEMES, S_NEXT_DAY, S_VARIANTS, S_DIAG, S_REVEAL, S_CAGE, S_STORE_WAIT_ANY, S_STORE_OFF_ANY,
    S_VARIANT_NAME, S_LIMIT = S_VARIANT_NAME + 3, S_MISTAKES, S_RESUME, S_SETTINGS, S_FINISH, S_REDO, S_LEADERBOARD };
enum { MENU_MAX = 14, TOOLS = 6 };
enum { ROW_NONE, ROW_FINISH, ROW_REDO, ROW_TARGET = 303, REDO_KEY = 304 };
enum { G_NONE = -1, G_HEART, G_PLUS, G_PLAY, G_CHART, G_CALENDAR, G_GEAR, G_BACK, G_SHARE, G_CLOSE, G_TROPHY, G_STAR, G_EYE, G_CLOCK, G_RESTORE };

@interface BoardElement : UIAccessibilityElement
@property (nonatomic) int target;
@end

@interface BoardView : UIView {
    NSString *const *text;
    NSString *langCode;
    BOOL dark, highContrast;
    int forcedStyle, menuPage;
    UIColor *cBg, *cLine, *cThick, *cGiven, *cEntered, *cWrong, *cNote, *cUnit, *cSame, *cSelected, *cKey, *cKeyText, *cMuted, *cPanel, *cDim, *cAccent, *cCorner, *cDiag;
    UIColor *palette[7];
    CGFloat insetL, insetT, insetR, insetB;
    BOOL landscape;
    CGFloat boardX, boardY, boardSize, cell;
    CGFloat topX, topY, topW, topH;
    CGFloat msgX, msgY, msgW, msgH;
    CGFloat toolX[TOOLS], toolY, toolW, toolH, toolInset;
    CGFloat keyX[9], keyY[9], keyW, keyH;
    CGFloat keyDigit, keyCount, keySlopTop, keySlopBottom, keySlopSide, keyInset;
    BOOL menuOpen, wasGenerating, statsOpen, idle, colorMode, variantsOpen;
    int layoutN;
    int downTarget;
    NSTimer *timer;
    CGFloat menuX, menuW, menuTop, menuRowH, menuTitleH;
    int menuRows;
    int menuItems[MENU_MAX][THEMES + 1], menuItemCount[MENU_MAX];
    CGFloat statsX, statsW, statsTop, statsRowH;
    int statsLines;
    CGFloat menuScale[MENU_MAX];
    int cursor, menuCursor;
    NSMutableDictionary *axElements;
    NSString *axLastMessage;
#ifdef SELFTEST
    int demoDigit;
#endif
}
- (BOOL)overlay;
- (int)rowAction;
- (NSString *)rowLabel;
- (void)syncLayout;
- (CGRect)targetRect:(int)t;
- (int)targetAt:(CGPoint)p;
- (CGRect)rowRect;
@end

@interface BoardView (Leaderboard)
- (void)openBoard;
@end

void startBoard(void);
void postScore(int level, int seconds);

extern Game game;
extern Sudoku engine;
extern Variant *variant;
extern NSString *dailyDate;
extern BOOL dailyArchive;
extern BOOL ranked;
int64_t nowMs(void);
void useVariant(Variant *next);
BOOL restoreVariant(NSUserDefaults *defaults);
void saveGame(void);
BOOL hasHalf(int level);
void putHalf(int level, NSString *half);
void stashHalf(void);
void loadHalves(NSUserDefaults *defaults);

@interface BoardView (Save)
- (void)resumeHalf:(int)level;
@end

extern BOOL recorded;

extern BOOL pricesFetched;

extern BOOL dailyMenu;
extern NSString *dailyDay;
NSString *todayKey(void);
NSString *shiftDay(NSString *day, int days);
int dailySeed(NSString *day, int level);
void logDay(NSString *key, NSString *day);
BOOL daySolved(NSString *day);
int dailyStreak(void);

@interface BoardView (Daily)
- (NSString *)dateText:(NSString *)day;
@end

UIColor *rgb(uint32_t argb);
CGFloat textWidth(NSString *s, CGFloat size, int style);
CGFloat fit(NSString *s, CGFloat size, CGFloat maxWidth);
void drawText(NSString *s, CGFloat cx, CGFloat cy, CGFloat size, UIColor *color, int style);
void fillRect(CGFloat l, CGFloat t, CGFloat r, CGFloat b, UIColor *color, CGFloat radius);
void strokeSetup(CGContextRef c, UIColor *color, CGFloat width);
void drawLabel(NSString *label, int glyph, CGRect r, CGFloat size, UIColor *color, int style);

void loadStats(int *a);
void recordStart(int level);
void recordSolved(int level, int seconds, NSString *day, BOOL archive);

@interface BoardView (Stats)
- (void)layoutStats;
- (CGRect)statsCloseRect;
- (NSArray *)statsRow:(int)level stats:(const int *)a;
- (void)drawStats;
- (int)statsTargetAt:(CGPoint)p;
- (NSString *)statsSummary;
- (void)closeStats;
@end

@interface BoardView (Support)
- (void)addSupportRows;
- (void)storeChanged;
- (NSString *)supportStatus;
- (NSString *)supportLabel:(int)target spoken:(BOOL)spoken;
- (BOOL)requestReviewIfDue;
- (void)supportAction:(int)t;
@end

extern BOOL supporter, tipped;
extern int storeStatus;
void setSupporter(BOOL active);
void startStore(void);
void loadStore(void);
BOOL pricesDue(void);

extern BoardView *current;
extern int menuKind;

extern NSString *localized[];
extern NSString *const DIGITS[];
NSString *loadTexts(void);

extern int theme;
BOOL themeOpen(int k);
int activeTheme(void);

@interface BoardView (Theme)
- (void)applyTheme;
- (int)themeCount;
- (int)themeAt:(int)slot;
- (CGFloat)themeUnit:(CGRect)row;
- (CGRect)themeRect:(int)item inRow:(CGRect)row;
- (UIColor *)themeAccent:(int)k;
- (void)drawThemeRow:(CGRect)row;
- (void)setTheme:(int)value;
@end

@interface BoardView (Accessibility)
- (BOOL)isAccessibilityElement;
- (BoardElement *)axElement:(int)key frame:(CGRect)frame label:(NSString *)label value:(NSString *)value traits:(UIAccessibilityTraits)traits;
- (NSString *)cellValue:(int)i;
- (NSString *)cageLabel:(int)i;
- (NSArray *)accessibilityElements;
- (void)activateTarget:(int)t;
@end

extern int pendingLevel;
extern BOOL showTimer;
@interface BoardView (Input)
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event;
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event;
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event;
- (void)downAt:(CGPoint)p;
- (void)moveAt:(CGPoint)p;
- (void)upAt:(CGPoint)p;
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event;
- (void)moveSelection:(int)dir;
- (int)neighborOf:(int)from dir:(int)dir;
- (void)drawRing:(CGRect)r;
- (void)moveCursor:(int)dir;
- (void)swipe:(UISwipeGestureRecognizer *)g;
- (BOOL)handlePress:(UIPress *)press;
@end

@interface BoardView (Timer)
- (void)shown;
- (void)hidden;
- (void)focusChanged:(BOOL)focused;
- (BOOL)focused;
- (void)input;
- (void)resumeIfAllowed;
- (void)stopTimer;
- (void)run;
- (NSString *)clockString:(int64_t)ms;
@end


@interface BoardView (Share)
- (void)explain;
- (BOOL)explainable;
- (NSString *)langPath;
- (BOOL)canShare;
- (NSString *)shareText;
- (void)share;
@end

@interface BoardView (BoardDrawing)
- (void)drawBoard;
- (void)drawCages:(const VariantShape *)shape;
- (void)drawKeys;
- (void)drawCrossed:(int)d x:(CGFloat)nx y:(CGFloat)ny size:(CGFloat)size;
- (NSString *)hintMessage;
- (void)drawRowAction;
- (void)drawMessage;
- (void)drawIcon:(int)kind cx:(CGFloat)cx cy:(CGFloat)cy size:(CGFloat)s color:(UIColor *)color;
- (NSString *)toolLabel:(int)i;
- (void)drawTools;
- (void)drawTop:(BOOL)generating;
@end

@interface BoardView (Settings)
- (void)addSettingsRows;
- (void)settingsAction:(int)t;
@end

@interface BoardView (Play)
- (void)act:(int)t;
- (void)finish:(BOOL)changed;
- (void)startGame:(int)level;
@end


@interface BoardView (Menu)
- (BOOL)cancellable;
- (void)addMenuRow:(int)a second:(int)b;
- (void)buildMenu;
- (int)titleLines;
- (NSString *)mistakeCount;
- (NSString *)mistakesLine;
- (NSString *)bestLine;
- (void)layoutMenu;
- (CGFloat)menuRowY:(int)row;
- (CGRect)menuItemRect:(int)row item:(int)item;
- (CGRect)menuRowRect:(int)row;
- (BOOL)menuText:(int)target;
- (CGRect)menuRectOf:(int)target;
- (int)menuFlatCount;
- (int)menuFlatTarget:(int)index;
- (NSString *)gameName;
- (NSArray *)titleTexts;
- (void)drawMenu;
- (int)menuTargetAt:(CGPoint)p;
- (void)menuAction:(int)t;
- (void)showPage:(int)page;
- (BOOL)menuEnabled:(int)target;
- (void)openMenu;
- (void)closeMenu;
- (NSString *)levelName:(int)level;
- (NSString *)levelText;
- (int)menuGlyph:(int)target;
- (NSString *)menuLabel:(int)target;
@end

#ifdef SELFTEST
@interface BoardView (Selftest)
- (CGPoint)menuPointOf:(int)target;
- (void)axDump:(int)step;
- (void)press:(CGPoint)p;
- (CGPoint)cellPoint:(int)i;
- (void)selftest:(NSNumber *)stepNumber;
- (void)solveTest:(NSNumber *)stepNumber;
- (void)themesTest:(NSNumber *)stepNumber;
- (void)supportTest:(NSNumber *)stepNumber;
- (void)variants:(NSNumber *)stepNumber;
- (void)snapshot:(NSString *)name;
- (void)demo:(NSNumber *)stepNumber;
- (void)crossTest:(NSNumber *)stepNumber;
- (void)livesTest:(NSNumber *)stepNumber;
- (void)finishTest:(NSNumber *)stepNumber;
- (void)iconsTest:(NSNumber *)stepNumber;
- (void)colorTest:(NSNumber *)stepNumber;
@end
#endif

#pragma GCC visibility pop

#endif
