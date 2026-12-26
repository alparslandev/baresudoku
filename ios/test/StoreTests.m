#import <XCTest/XCTest.h>
#import <StoreKitTest/StoreKitTest.h>

@interface StoreTests : XCTestCase
@end

@implementation StoreTests

- (void)refund:(SKTestSession *)shop {
    for (SKTestTransaction *item in shop.allTransactions) {
        if (item.cancelDate || item.state != SKPaymentTransactionStatePurchased || ![item.productIdentifier isEqualToString:@"com.baresudoku.supporter"]) continue;
        NSError *error = nil;
        XCTAssertTrue([shop refundTransactionWithIdentifier:item.identifier error:&error], @"%@", error);
        return;
    }
    XCTFail(@"İade edilecek Destekçi işlemi bulunamadı");
}

- (void)testRefund {
    self.continueAfterFailure = NO;
    XCUIApplication *app = [XCUIApplication new];
    app.launchArguments = @[@"-AppleLanguages", @"(en)", @"-AppleLocale", @"en_US"];
    [app launch];
    [app terminate];
    NSError *error = nil;
    SKTestSession *shop = [[SKTestSession alloc] initWithConfigurationFileNamed:@"Products" error:&error];
    XCTAssertNotNil(shop, @"%@", error);
    shop.disableDialogs = YES;
    [shop clearTransactions];
    [app launch];
    if (app.buttons[@"New game"].exists) [app.buttons[@"New game"] tap];
    XCUIElement *support = app.buttons[@"♥ Support Bare Sudoku"];
    XCTAssertTrue([support waitForExistenceWithTimeout:8]);
    [support tap];
    XCUIElement *buy = [app.buttons matchingPredicate:[NSPredicate predicateWithFormat:@"label BEGINSWITH %@", @"Become a supporter ·"]].firstMatch;
    XCTAssertTrue([buy waitForExistenceWithTimeout:10]);
    [buy tap];
    XCUIElement *green = app.buttons[@"Theme: Green"];
    XCTAssertTrue([green waitForExistenceWithTimeout:10]);
    [green tap];
    [app.buttons[@"Cancel"] tap];
    XCTAssertTrue(app.buttons[@"Green"].selected);
    [app.buttons[@"Variants"] tap];
    XCTAssertTrue(app.buttons[@"Killer Sudoku"].exists);
    [self refund:shop];
    XCTAssertTrue([support waitForExistenceWithTimeout:10], @"İade sonrası varyant menüsü kapanmadı");
    XCTAssertFalse(app.buttons[@"Killer Sudoku"].exists);
    XCTAssertTrue(app.buttons[@"Blue"].selected);
    [app terminate];
    [app launch];
    if (app.buttons[@"New game"].exists) [app.buttons[@"New game"] tap];
    XCTAssertTrue([support waitForExistenceWithTimeout:8]);
    [support tap];
    [app.buttons[@"Restore purchases"] tap];
    XCTAssertTrue([app.staticTexts[@"No purchases to restore"] waitForExistenceWithTimeout:10]);
    XCTAssertTrue([buy waitForExistenceWithTimeout:8]);
    [buy tap];
    XCTAssertTrue([green waitForExistenceWithTimeout:10]);
    XCTAssertTrue(green.selected);
    [app.buttons[@"Cancel"] tap];
    [app.buttons[@"Variants"] tap];
    [app.buttons[@"Killer Sudoku"] tap];
    [app.buttons[@"Easy"] tap];
    XCUIElement *board = [app.staticTexts matchingPredicate:[NSPredicate predicateWithFormat:@"label BEGINSWITH %@", @"Killer Sudoku,"]].firstMatch;
    XCTAssertTrue([board waitForExistenceWithTimeout:10]);
    [app.buttons[@"New game"] tap];
    [self refund:shop];
    XCTAssertTrue([support waitForExistenceWithTimeout:10]);
    XCTAssertTrue(app.buttons[@"Daily Sudoku"].exists);
    [app.buttons[@"Daily Sudoku"] tap];
    XCTAssertFalse(app.buttons[@"‹ Previous day"].exists);
    [app terminate];
    [app launch];
    XCTAssertTrue([board waitForExistenceWithTimeout:10]);
    [app.buttons[@"New game"] tap];
    XCTAssertFalse(app.buttons[@"Killer Sudoku"].exists);
    XCTAssertTrue(app.buttons[@"Daily Sudoku"].exists);
    [support tap];
    XCTAssertTrue([buy waitForExistenceWithTimeout:10]);
    [buy tap];
    XCTAssertTrue([green waitForExistenceWithTimeout:10]);
    [app terminate];
    [self refund:shop];
    [app launch];
    XCTAssertTrue([board waitForExistenceWithTimeout:10]);
    [app.buttons[@"New game"] tap];
    XCTAssertTrue([support waitForExistenceWithTimeout:10]);
    XCTAssertFalse(app.buttons[@"Killer Sudoku"].exists);
    XCTAssertTrue(app.buttons[@"Blue"].selected);
}

@end
