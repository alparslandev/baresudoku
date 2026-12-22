#include "app.h"

typedef LONG (WINAPI *PackageFamilyNameFn)(UINT32 *, PWSTR);

bool packageFamily(wchar_t *family, UINT32 size) {
    PackageFamilyNameFn fn = (PackageFamilyNameFn)(void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetCurrentPackageFamilyName");
    return fn && fn(&size, family) == ERROR_SUCCESS;
}

typedef HRESULT (WINAPI *ActivationFactoryFn)(HSTRING, REFIID, void **);
typedef HRESULT (WINAPI *StringCreateFn)(PCWSTR, UINT32, HSTRING *);
typedef HRESULT (WINAPI *StringDeleteFn)(HSTRING);
typedef HRESULT (WINAPI *StringDuplicateFn)(HSTRING, HSTRING *);
typedef PCWSTR (WINAPI *StringBufferFn)(HSTRING, UINT32 *);

static ActivationFactoryFn roActivationFactory;
static StringCreateFn hstringCreate;
static StringDeleteFn hstringDelete;
static StringDuplicateFn hstringDuplicate;
static StringBufferFn hstringBuffer;

static bool winrtLoad() {
    if (hstringBuffer) return true;
    HMODULE combase = LoadLibraryW(L"combase.dll");
    if (!combase) return false;
    roActivationFactory = (ActivationFactoryFn)(void *)GetProcAddress(combase, "RoGetActivationFactory");
    hstringCreate = (StringCreateFn)(void *)GetProcAddress(combase, "WindowsCreateString");
    hstringDelete = (StringDeleteFn)(void *)GetProcAddress(combase, "WindowsDeleteString");
    hstringDuplicate = (StringDuplicateFn)(void *)GetProcAddress(combase, "WindowsDuplicateString");
    StringBufferFn buffer = (StringBufferFn)(void *)GetProcAddress(combase, "WindowsGetStringRawBuffer");
    if (!roActivationFactory || !hstringCreate || !hstringDelete || !hstringDuplicate || !buffer) return false;
    hstringBuffer = buffer;
    return true;
}

static HSTRING hstringOf(const wchar_t *s) {
    HSTRING h = NULL;
    if (hstringCreate(s, (UINT32)wcslen(s), &h) != S_OK) h = NULL;
    return h;
}

static void hstringCopy(HSTRING h, wchar_t *out, size_t cap) {
    UINT32 n = 0;
    PCWSTR s = hstringBuffer(h, &n);
    if (!s || n >= cap) n = 0;
    if (n) memcpy(out, s, n * sizeof(wchar_t));
    out[n] = 0;
}

static bool hstringIs(HSTRING h, const wchar_t *s) {
    UINT32 n = 0;
    PCWSTR b = hstringBuffer(h, &n);
    return b && n == wcslen(s) && memcmp(b, s, n * sizeof(wchar_t)) == 0;
}

struct IStoreAsync : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown *handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown **handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(IInspectable **results) = 0;
};

struct IStringIterator : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Current(HSTRING *current) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_HasCurrent(boolean *hasCurrent) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveNext(boolean *hasCurrent) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMany(UINT32 capacity, HSTRING *items, UINT32 *actual) = 0;
};

struct IStringIterable : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE First(IStringIterator **first) = 0;
};

struct IStorePair : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Key(HSTRING *key) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Value(IInspectable **value) = 0;
};

struct IStorePairIterator : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Current(IStorePair **current) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_HasCurrent(boolean *hasCurrent) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveNext(boolean *hasCurrent) = 0;
};

struct IStorePairIterable : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE First(IStorePairIterator **first) = 0;
};

struct IStorePrice : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_FormattedBasePrice(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_FormattedPrice(HSTRING *value) = 0;
};

struct IStoreProduct : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_StoreId(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Language(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Title(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Description(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ProductKind(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_HasDigitalDownload(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Keywords(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Images(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Videos(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Skus(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsInUserCollection(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Price(IStorePrice **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedJsonData(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_LinkUri(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIsAnySkuInstalledAsync(IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE RequestPurchaseAsync(IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE RequestPurchaseWithPurchasePropertiesAsync(IInspectable *properties, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_InAppOfferToken(HSTRING *value) = 0;
};

struct IStoreProductQueryResult : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Products(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedError(HRESULT *value) = 0;
};

struct IStorePurchaseResult : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Status(INT32 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedError(HRESULT *value) = 0;
};

struct IStoreLicense : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_SkuStoreId(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsActive(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExpirationDate(INT64 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedJsonData(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_InAppOfferToken(HSTRING *value) = 0;
};

struct IStoreAppLicense : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_SkuStoreId(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsActive(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsTrial(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExpirationDate(INT64 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedJsonData(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AddOnLicenses(IInspectable **value) = 0;
};

struct IStoreContext : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_User(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_OfflineLicensesChanged(IUnknown *handler, INT64 *token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_OfflineLicensesChanged(INT64 token) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCustomerPurchaseIdAsync(HSTRING serviceTicket, HSTRING publisherUserId, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCustomerCollectionsIdAsync(HSTRING serviceTicket, HSTRING publisherUserId, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAppLicenseAsync(IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStoreProductForCurrentAppAsync(IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStoreProductsAsync(IStringIterable *productKinds, IStringIterable *storeIds, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAssociatedStoreProductsAsync(IStringIterable *productKinds, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAssociatedStoreProductsWithPagingAsync(IStringIterable *productKinds, UINT32 maxItemsToRetrievePerPage, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserCollectionAsync(IStringIterable *productKinds, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserCollectionWithPagingAsync(IStringIterable *productKinds, UINT32 maxItemsToRetrievePerPage, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE ReportConsumableFulfillmentAsync(HSTRING productStoreId, UINT32 quantity, GUID trackingId, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetConsumableBalanceRemainingAsync(HSTRING productStoreId, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE AcquireStoreLicenseForOptionalPackageAsync(IInspectable *optionalPackage, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE RequestPurchaseAsync(HSTRING storeId, IStoreAsync **operation) = 0;
};

struct IStoreContextStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetDefault(IStoreContext **value) = 0;
};

static const GUID IID_STORE_CONTEXT_STATICS = {0x9c06ee5f, 0x15c0, 0x4e72, {0x93, 0x30, 0xd6, 0x19, 0x1c, 0xeb, 0xd1, 0x9c}};
static const GUID IID_STRING_ITERABLE = {0xe2fcc7c1, 0x3bfc, 0x5a0b, {0xb2, 0xb0, 0x72, 0xe7, 0x69, 0xd1, 0xcb, 0x7e}};
static const GUID IID_STRING_ITERATOR = {0x8c304ebb, 0x6615, 0x50a4, {0x88, 0x29, 0x87, 0x9e, 0xcd, 0x44, 0x32, 0x36}};
static const GUID IID_PRODUCT_PAIRS = {0x78a33722, 0xabfb, 0x57c0, {0x85, 0x3f, 0x56, 0x16, 0xa3, 0xab, 0x8d, 0x57}};
static const GUID IID_LICENSE_PAIRS = {0xca8ba445, 0x6f4d, 0x5da9, {0x95, 0xee, 0x42, 0xcf, 0x11, 0x8d, 0xef, 0x63}};

enum { PURCHASE_SUCCEEDED = 0, PURCHASE_ALREADY_OWNED = 1, PURCHASE_NOT_PURCHASED = 2 };
enum { STORE_PRODUCTS, STORE_LICENSE, STORE_PURCHASE, STORE_FULFILL, STORE_OPS };

static const wchar_t *const OFFER_IDS[OFFERS] = {L"com.baresudoku.supporter", L"com.baresudoku.tip.small", L"com.baresudoku.tip.medium", L"com.baresudoku.tip.large"};
static const wchar_t *const KIND_NAMES[KINDS] = {L"Durable", L"Consumable", L"UnmanagedConsumable"};

struct Offer {
    wchar_t storeId[32];
    wchar_t price[48];
};
static Offer offers[OFFERS];
static int offerCount;
static HSTRING kindStrings[KINDS];
static IUnknown *freeThreadedMarshaler;
static IStoreContext *storeContext;
static IStoreAsync *storeOps[STORE_OPS];
static bool storeMissing, restoring;
bool productsAsked, pricesFetched, supporter, tipped;
static int purchasing;
int storeStatus;

template <class Interface, const GUID &Iid>
class AgileObject : public Interface {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **out) {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IInspectable) || riid == __uuidof(IAgileObject) || riid == Iid) {
            *out = this;
            this->AddRef();
            return S_OK;
        }
        if (riid == __uuidof(IMarshal) && freeThreadedMarshaler) return freeThreadedMarshaler->QueryInterface(riid, out);
        *out = NULL;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE GetIids(ULONG *count, IID **iids) {
        *iids = (IID *)CoTaskMemAlloc(sizeof(IID));
        *count = *iids ? 1 : 0;
        if (!*iids) return E_OUTOFMEMORY;
        **iids = Iid;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetRuntimeClassName(HSTRING *name) {
        *name = NULL;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetTrustLevel(TrustLevel *level) {
        *level = BaseTrust;
        return S_OK;
    }
};

class KindIterator final : public AgileObject<IStringIterator, IID_STRING_ITERATOR> {
    LONG refs = 1;
    UINT32 at = 0;
public:
    ULONG STDMETHODCALLTYPE AddRef() { return (ULONG)InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() {
        LONG left = InterlockedDecrement(&refs);
        if (left == 0) free(this);
        return (ULONG)left;
    }
    HRESULT STDMETHODCALLTYPE get_Current(HSTRING *current) {
        *current = NULL;
        return at < KINDS ? hstringDuplicate(kindStrings[at], current) : E_BOUNDS;
    }
    HRESULT STDMETHODCALLTYPE get_HasCurrent(boolean *hasCurrent) {
        *hasCurrent = at < KINDS;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE MoveNext(boolean *hasCurrent) {
        if (at < KINDS) at++;
        *hasCurrent = at < KINDS;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetMany(UINT32 capacity, HSTRING *items, UINT32 *actual) {
        UINT32 n = 0;
        while (n < capacity && at < KINDS && hstringDuplicate(kindStrings[at], &items[n]) == S_OK) {
            n++;
            at++;
        }
        *actual = n;
        return S_OK;
    }
};

class KindList final : public AgileObject<IStringIterable, IID_STRING_ITERABLE> {
public:
    ULONG STDMETHODCALLTYPE AddRef() { return 1; }
    ULONG STDMETHODCALLTYPE Release() { return 1; }
    HRESULT STDMETHODCALLTYPE First(IStringIterator **first) {
        void *memory = malloc(sizeof(KindIterator));
        *first = memory ? new (memory) KindIterator() : NULL;
        return *first ? S_OK : E_OUTOFMEMORY;
    }
};
static KindList kindList;

static bool storeOpen() {
    if (storeContext) return true;
    if (storeMissing) return false;
    storeMissing = true;
    wchar_t family[256];
    if (!packageFamily(family, 256) || !winrtLoad()) return false;
    HSTRING name = hstringOf(L"Windows.Services.Store.StoreContext");
    IStoreContextStatics *statics = NULL;
    HRESULT hr = name ? roActivationFactory(name, IID_STORE_CONTEXT_STATICS, (void **)&statics) : E_FAIL;
    if (name) hstringDelete(name);
    if (hr != S_OK || !statics) return false;
    hr = statics->GetDefault(&storeContext);
    statics->Release();
    if (hr != S_OK || !storeContext) {
        storeContext = NULL;
        return false;
    }
    IInitializeWithWindow *owner = NULL;
    if (storeContext->QueryInterface(__uuidof(IInitializeWithWindow), (void **)&owner) == S_OK) {
        owner->Initialize(window);
        owner->Release();
    }
    for (int k = 0; k < KINDS; k++) kindStrings[k] = hstringOf(KIND_NAMES[k]);
    if (CoCreateFreeThreadedMarshaler(NULL, &freeThreadedMarshaler) != S_OK) freeThreadedMarshaler = NULL;
    storeMissing = false;
    return true;
}

static void storeWatch() {
    if (window) SetTimer(window, TIMER_STORE, 150, NULL);
}

static bool storeBegan(int kind, HRESULT hr) {
    if (hr != S_OK || !storeOps[kind]) {
        if (storeOps[kind]) storeOps[kind]->Release();
        storeOps[kind] = NULL;
        return false;
    }
    storeWatch();
    return true;
}

void unlockSupporter() {
    supporter = true;
    prefSet("sp", "1");
    applyTheme();
    invalidate();
}

static void rememberTip() {
    tipped = true;
    prefSet("tp", "1");
}

static int offerOf(HSTRING token) {
    for (int k = 0; k < OFFERS; k++) if (hstringIs(token, OFFER_IDS[k])) return k;
    return -1;
}

static void forEachValue(IInspectable *map, const GUID &pairs, void (*visit)(IInspectable *)) {
    IStorePairIterable *iterable = NULL;
    if (map->QueryInterface(pairs, (void **)&iterable) != S_OK || !iterable) return;
    IStorePairIterator *it = NULL;
    if (iterable->First(&it) == S_OK && it) {
        boolean more = 0;
        if (it->get_HasCurrent(&more) != S_OK) more = 0;
        while (more) {
            IStorePair *pair = NULL;
            if (it->get_Current(&pair) == S_OK && pair) {
                IInspectable *value = NULL;
                if (pair->get_Value(&value) == S_OK && value) {
                    visit(value);
                    value->Release();
                }
                pair->Release();
            }
            if (it->MoveNext(&more) != S_OK) more = 0;
        }
        it->Release();
    }
    iterable->Release();
}

static void offerFound(IInspectable *value) {
    IStoreProduct *product = (IStoreProduct *)value;
    HSTRING token = NULL;
    if (product->get_InAppOfferToken(&token) != S_OK) return;
    int k = offerOf(token);
    hstringDelete(token);
    if (k < 0) return;
    HSTRING id = NULL;
    if (product->get_StoreId(&id) != S_OK) return;
    hstringCopy(id, offers[k].storeId, 32);
    hstringDelete(id);
    if (!offers[k].storeId[0]) return;
    offerCount++;
    IStorePrice *price = NULL;
    if (product->get_Price(&price) == S_OK && price) {
        HSTRING formatted = NULL;
        if (price->get_FormattedPrice(&formatted) == S_OK) {
            hstringCopy(formatted, offers[k].price, 48);
            hstringDelete(formatted);
        }
        price->Release();
    }
    boolean owned = 0;
    if (k == SUPPORTER_OFFER && product->get_IsInUserCollection(&owned) == S_OK && owned) unlockSupporter();
}

static void licenseFound(IInspectable *value) {
    IStoreLicense *license = (IStoreLicense *)value;
    HSTRING token = NULL;
    boolean active = 0;
    if (license->get_InAppOfferToken(&token) != S_OK) return;
    if (offerOf(token) == SUPPORTER_OFFER && license->get_IsActive(&active) == S_OK && active) unlockSupporter();
    hstringDelete(token);
}

static void productsArrived(IInspectable *result) {
    IInspectable *map = NULL;
    if (!result || ((IStoreProductQueryResult *)result)->get_Products(&map) != S_OK || !map) return;
    offerCount = 0;
    memset(offers, 0, sizeof offers);
    forEachValue(map, IID_PRODUCT_PAIRS, offerFound);
    map->Release();
}

static void licenseArrived(IInspectable *result) {
    IInspectable *map = NULL;
    if (result && ((IStoreAppLicense *)result)->get_AddOnLicenses(&map) == S_OK && map) {
        forEachValue(map, IID_LICENSE_PAIRS, licenseFound);
        map->Release();
    }
    if (!restoring) return;
    restoring = false;
    storeStatus = !result ? S_STORE_FAIL : supporter ? S_THANKS : S_NOTHING;
}

static void storeFulfill(int k) {
    GUID tracking;
    if (storeOps[STORE_FULFILL] || !offers[k].storeId[0] || CoCreateGuid(&tracking) != S_OK) return;
    HSTRING id = hstringOf(offers[k].storeId);
    if (!id) return;
    storeBegan(STORE_FULFILL, storeContext->ReportConsumableFulfillmentAsync(id, 1, tracking, &storeOps[STORE_FULFILL]));
    hstringDelete(id);
}

static void purchaseArrived(IInspectable *result) {
    INT32 status = -1;
    if (result && ((IStorePurchaseResult *)result)->get_Status(&status) != S_OK) status = -1;
    if (status == PURCHASE_SUCCEEDED || status == PURCHASE_ALREADY_OWNED) {
        if (purchasing == SUPPORTER_OFFER) {
            unlockSupporter();
        } else {
            storeFulfill(purchasing);
            rememberTip();
        }
        storeStatus = S_THANKS;
    } else {
        storeStatus = status == PURCHASE_NOT_PURCHASED ? 0 : S_STORE_FAIL;
    }
}

void storePoll() {
    for (int kind = 0; kind < STORE_OPS; kind++) {
        IStoreAsync *op = storeOps[kind];
        if (!op) continue;
        IAsyncInfo *info = NULL;
        AsyncStatus status = Error;
        if (op->QueryInterface(__uuidof(IAsyncInfo), (void **)&info) != S_OK) info = NULL;
        if (info && info->get_Status(&status) != S_OK) status = Error;
        if (status == Started) {
            info->Release();
            continue;
        }
        IInspectable *result = NULL;
        if (status != Completed || op->GetResults(&result) != S_OK) result = NULL;
        if (info) {
            info->Close();
            info->Release();
        }
        op->Release();
        storeOps[kind] = NULL;
        if (kind == STORE_PRODUCTS) productsArrived(result);
        else if (kind == STORE_LICENSE) licenseArrived(result);
        else if (kind == STORE_PURCHASE) purchaseArrived(result);
        if (result) result->Release();
    }
    for (int kind = 0; kind < STORE_OPS; kind++) if (storeOps[kind]) storeWatch();
    invalidate();
}

void storeLoad() {
    if (storeOps[STORE_PRODUCTS] || offerCount > 0) return;
    productsAsked = true;
    if (storeOpen()) storeBegan(STORE_PRODUCTS, storeContext->GetAssociatedStoreProductsAsync(&kindList, &storeOps[STORE_PRODUCTS]));
    invalidate();
}

void storeCheckLicense() {
    if (storeOps[STORE_LICENSE] || !storeOpen()) return;
    storeBegan(STORE_LICENSE, storeContext->GetAppLicenseAsync(&storeOps[STORE_LICENSE]));
}

void storeBuy(int k) {
    if (storeOps[STORE_PURCHASE]) return;
    if (!storeOpen() || !offers[k].storeId[0]) {
        storeStatus = S_STORE_OFF_ANY;
        storeLoad();
        return;
    }
    HSTRING id = hstringOf(offers[k].storeId);
    if (!id || !storeBegan(STORE_PURCHASE, storeContext->RequestPurchaseAsync(id, &storeOps[STORE_PURCHASE]))) {
        storeStatus = S_STORE_FAIL;
    } else {
        purchasing = k;
        storeStatus = S_STORE_WAIT_ANY;
    }
    if (id) hstringDelete(id);
}

void storeRestore() {
    if (!storeOpen()) {
        storeStatus = S_STORE_OFF_ANY;
        return;
    }
    storeCheckLicense();
    restoring = storeOps[STORE_LICENSE] != NULL;
    storeStatus = restoring ? S_STORE_WAIT_ANY : S_STORE_FAIL;
}

static const wchar_t *const TIP_HEARTS[TIPS] = {L"♥", L"♥♥", L"♥♥♥"};

Str supportLabel(int target) {
    if (target == MENU_BUY) {
        const wchar_t *price = offers[SUPPORTER_OFFER].price;
        return price[0] ? format(L"%ls · %ls", text[S_BECOME], price) : format(L"%ls", text[S_BECOME]);
    }
    if (target >= MENU_TIP && target < MENU_TIP + TIPS) {
        int i = target - MENU_TIP;
        const wchar_t *price = offers[i + 1].price;
        return price[0] ? format(L"%ls %ls", TIP_HEARTS[i], price) : format(L"%ls", TIP_HEARTS[i]);
    }
    return format(L"%ls", text[S_RESTORE]);
}

const wchar_t *supportStatus() {
    if (storeStatus) return text[storeStatus];
    if (productsAsked && offerCount == 0 && !storeOps[STORE_PRODUCTS]) return text[S_STORE_OFF_ANY];
    return NULL;
}
