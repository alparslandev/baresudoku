#import <StoreKit/StoreKit.h>
#include "BoardView.h"

static NSString *const SUPPORTER_PRODUCT = @"com.baresudoku.supporter";
static NSString *const TIP_PRODUCTS[TIPS] = {@"com.baresudoku.tip.small", @"com.baresudoku.tip.medium", @"com.baresudoku.tip.large"};
static NSString *const TIP_HEARTS[TIPS] = {@"\u2665", @"\u2665\u2665", @"\u2665\u2665\u2665"};
static NSString *const REVIEW_URL = @"https://apps.apple.com/app/id6817510508?action=write-review";

BOOL supporter, tipped;

static const int PRICE_FETCH_CELLS_LEFT = 10;

static int cellsLeft(void) {
    int left = 0;
    for (int i = 0; i < game.size; i++) if (!game.value[i]) left++;
    return left;
}

static const int REVIEW_EVERY = 2;

static BOOL reviewDue(int solvedTotal) {
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    int asked = (int)[defaults integerForKey:@"rv"];
    if (solvedTotal < REVIEW_EVERY || solvedTotal - asked < REVIEW_EVERY) return NO;
    [defaults setInteger:solvedTotal forKey:@"rv"];
    return YES;
}

@interface SupporterTransactions : NSObject
+ (void)observe:(NSString *)product changed:(void (^)(BOOL))changed;
@end

@interface Store : NSObject <SKProductsRequestDelegate, SKPaymentTransactionObserver>
@end

static Store *store;
static NSMutableDictionary<NSString *, SKProduct *> *products;
static SKProductsRequest *productsRequest;
static BOOL productsAsked;
int storeStatus;

void setSupporter(BOOL active) {
    supporter = active;
    [[NSUserDefaults standardUserDefaults] setBool:active forKey:@"sp"];
    if (!active && storeStatus == S_THANKS) storeStatus = 0;
}

static void rememberTip(void) {
    tipped = YES;
    [[NSUserDefaults standardUserDefaults] setBool:YES forKey:@"tp"];
}

@implementation Store
- (void)load {
    if (productsRequest || products.count > 0) return;
    productsAsked = YES;
    NSMutableSet *ids = [NSMutableSet setWithObject:SUPPORTER_PRODUCT];
    for (int i = 0; i < TIPS; i++) [ids addObject:TIP_PRODUCTS[i]];
    productsRequest = [[SKProductsRequest alloc] initWithProductIdentifiers:ids];
    productsRequest.delegate = self;
    [productsRequest start];
}

- (void)productsRequest:(SKProductsRequest *)request didReceiveResponse:(SKProductsResponse *)response {
    dispatch_async(dispatch_get_main_queue(), ^{
        for (SKProduct *product in response.products) products[product.productIdentifier] = product;
        productsRequest = nil;
        [current storeChanged];
    });
}

- (void)request:(SKRequest *)request didFailWithError:(NSError *)error {
    dispatch_async(dispatch_get_main_queue(), ^{
        productsRequest = nil;
        [current storeChanged];
    });
}

- (void)buy:(NSString *)identifier {
    SKProduct *product = products[identifier];
    if (!product || ![SKPaymentQueue canMakePayments]) {
        storeStatus = S_STORE_OFF;
        [self load];
    } else {
        storeStatus = S_STORE_WAIT;
        [[SKPaymentQueue defaultQueue] addPayment:[SKPayment paymentWithProduct:product]];
    }
    [current storeChanged];
}

- (void)restore {
    storeStatus = S_STORE_WAIT;
    [[SKPaymentQueue defaultQueue] restoreCompletedTransactions];
    [current storeChanged];
}

- (void)paymentQueue:(SKPaymentQueue *)queue updatedTransactions:(NSArray<SKPaymentTransaction *> *)transactions {
    for (SKPaymentTransaction *transaction in transactions) {
        SKPaymentTransactionState state = transaction.transactionState;
        if (state == SKPaymentTransactionStatePurchased || state == SKPaymentTransactionStateRestored) {
            if ([transaction.payment.productIdentifier isEqualToString:SUPPORTER_PRODUCT]) setSupporter(YES);
            else rememberTip();
            storeStatus = S_THANKS;
            [queue finishTransaction:transaction];
        } else if (state == SKPaymentTransactionStateFailed) {
            storeStatus = transaction.error.code == SKErrorPaymentCancelled ? 0 : S_STORE_FAIL;
            [queue finishTransaction:transaction];
        } else if (state == SKPaymentTransactionStateDeferred) {
            storeStatus = S_STORE_WAIT;
        }
    }
    [current storeChanged];
}

- (void)paymentQueue:(SKPaymentQueue *)queue didRevokeEntitlementsForProductIdentifiers:(NSArray<NSString *> *)identifiers {
    if (![identifiers containsObject:SUPPORTER_PRODUCT]) return;
    setSupporter(NO);
    [current storeChanged];
}

- (void)paymentQueueRestoreCompletedTransactionsFinished:(SKPaymentQueue *)queue {
    if (storeStatus == S_STORE_WAIT) storeStatus = supporter ? S_THANKS : S_NOTHING;
    [current storeChanged];
}

- (void)paymentQueue:(SKPaymentQueue *)queue restoreCompletedTransactionsFailedWithError:(NSError *)error {
    storeStatus = error.code == SKErrorPaymentCancelled ? 0 : S_STORE_FAIL;
    [current storeChanged];
}
@end

static NSString *priceOf(NSString *identifier) {
    SKProduct *product = products[identifier];
    if (!product) return nil;
    NSNumberFormatter *formatter = [NSNumberFormatter new];
    formatter.numberStyle = NSNumberFormatterCurrencyStyle;
    formatter.locale = product.priceLocale;
    return [formatter stringFromNumber:product.price];
}

void startStore(void) {
    products = [NSMutableDictionary dictionary];
    store = [Store new];
    [[SKPaymentQueue defaultQueue] addTransactionObserver:store];
    [SupporterTransactions observe:SUPPORTER_PRODUCT changed:^(BOOL active) {
        if (supporter == active) return;
        setSupporter(active);
        [current storeChanged];
    }];
}

void loadStore(void) {
    [store load];
}

BOOL pricesDue(void) {
    return cellsLeft() <= PRICE_FETCH_CELLS_LEFT;
}

@implementation BoardView (Support)

- (void)addSupportRows {
    if (!supporter) {
        [self addMenuRow:MENU_PERKS second:0];
        [self addMenuRow:MENU_BUY second:0];
    }
    for (int i = 0; i < TIPS; i++) menuItems[menuRows][i] = MENU_TIP + i;
    menuScale[menuRows] = 1;
    menuItemCount[menuRows++] = TIPS;
    if ([self supportStatus]) [self addMenuRow:MENU_STATUS second:0];
}

- (void)storeChanged {
    if (!supporter) {
        variantsOpen = NO;
        if (!variantOpen(menuKind)) menuKind = -1;
        if (dailyMenu) dailyDay = todayKey();
        menuCursor = 0;
    }
    [self applyTheme];
    [self setNeedsDisplay];
    NSString *status = menuOpen || (game.active && game.solved) ? [self supportStatus] : nil;
    if (status && ![status isEqualToString:axLastMessage]) UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, status);
    if (status) axLastMessage = status;
    UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
}

- (NSString *)supportStatus {
    if (storeStatus) return text[storeStatus];
    if (productsAsked && products.count == 0) return text[S_STORE_OFF];
    return nil;
}

- (NSString *)supportLabel:(int)target spoken:(BOOL)spoken {
    if (target == MENU_BUY) {
        NSString *price = priceOf(SUPPORTER_PRODUCT);
        return price ? [NSString stringWithFormat:@"%@ \u00b7 %@", text[S_BECOME], price] : text[S_BECOME];
    }
    int i = target - MENU_TIP;
    NSString *price = priceOf(TIP_PRODUCTS[i]);
    if (spoken) return price ? [NSString stringWithFormat:@"%@, %@", text[S_TIP], price] : [NSString stringWithFormat:@"%@ %d", text[S_TIP], i + 1];
    return price ? [NSString stringWithFormat:@"%@ %@", TIP_HEARTS[i], price] : TIP_HEARTS[i];
}

- (BOOL)requestReviewIfDue {
#if TARGET_OS_TV
    return NO;
#else
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    int total = 0;
    for (int level = 0; level < SUDOKU_LEVELS; level++) total += a[level * 4 + 1];
    if (!reviewDue(total)) return NO;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.5 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        UIWindowScene *scene = self.window.windowScene;
        if (scene) [SKStoreReviewController requestReviewInScene:scene];
    });
    return YES;
#endif
}

- (void)supportAction:(int)t {
    if (t == MENU_BUY && !supporter) {
        [store buy:SUPPORTER_PRODUCT];
    } else if (t >= MENU_TIP && t < MENU_TIP + TIPS) {
        [store buy:TIP_PRODUCTS[t - MENU_TIP]];
    } else if (t == MENU_RESTORE) {
        [store restore];
    } else if (t == 418 && game.active && game.solved) {
#if !TARGET_OS_TV
        [[UIApplication sharedApplication] openURL:[NSURL URLWithString:REVIEW_URL] options:@{} completionHandler:nil];
#endif
    }
}

@end
