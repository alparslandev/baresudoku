package com.baresudoku;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.IntentSender;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.util.Base64;
import com.huawei.hmf.tasks.OnFailureListener;
import com.huawei.hmf.tasks.OnSuccessListener;
import com.huawei.hms.iap.Iap;
import com.huawei.hms.iap.IapApiException;
import com.huawei.hms.iap.IapClient;
import com.huawei.hms.iap.entity.ConsumeOwnedPurchaseReq;
import com.huawei.hms.iap.entity.InAppPurchaseData;
import com.huawei.hms.iap.entity.IsEnvReadyResult;
import com.huawei.hms.iap.entity.OrderStatusCode;
import com.huawei.hms.iap.entity.OwnedPurchasesReq;
import com.huawei.hms.iap.entity.OwnedPurchasesResult;
import com.huawei.hms.iap.entity.ProductInfo;
import com.huawei.hms.iap.entity.ProductInfoReq;
import com.huawei.hms.iap.entity.ProductInfoResult;
import com.huawei.hms.iap.entity.PurchaseIntentReq;
import com.huawei.hms.iap.entity.PurchaseIntentResult;
import com.huawei.hms.iap.entity.PurchaseResultInfo;
import com.huawei.hms.iap.util.IapClientHelper;
import com.huawei.hms.support.api.client.Status;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.KeyFactory;
import java.security.Signature;
import java.security.spec.X509EncodedKeySpec;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import org.json.JSONException;

final class Store {
    static final String SUPPORTER = "com.baresudoku.supporter";
    static final String[] TIPS = {"com.baresudoku.tip.small", "com.baresudoku.tip.medium", "com.baresudoku.tip.large"};
    static final String RESTORE = "";
    static final String DEFAULT_ALGORITHM = "SHA256WithRSA";
    static final String KEY_META = "com.baresudoku.iapkey";
    static final int BUY_REQUEST = 41;
    static final int SIGN_IN_REQUEST = 42;
    static final int SILENT = 0;
    static final int RESTORING = 1;
    static final int RECOVERING = 2;
    static final long PRICE_TO_MICROS = 10000;
    static final HashMap<String, ProductInfo> products = new HashMap<String, ProductInfo>();
    static int pending;
    static boolean asked;
    static boolean started;
    static boolean busy;
    static boolean prompted;
    static boolean coreOffered;
    static int status = SupportView.NONE;
    static String buying;
    static String afterSignIn;
    static String afterLoad;
    static String publicKey;

    static boolean supporter() {
        return MainActivity.prefs.getBoolean("sp", false);
    }

    static boolean paid() {
        return supporter() || MainActivity.prefs.getBoolean("tp", false);
    }

    static String price(String id) {
        ProductInfo product = products.get(id);
        return product == null ? null : product.getPrice();
    }

    static int shownStatus() {
        if (status != SupportView.NONE) return status;
        if (busy || pending > 0) return SupportView.WAIT;
        if (asked && products.isEmpty()) return SupportView.OFF;
        return SupportView.NONE;
    }

    static IapClient client(Context context) {
        return Iap.getIapClient(context.getApplicationContext());
    }

    static void changed() {
        BoardView view = MainActivity.current;
        if (view instanceof SupportView) ((SupportView) view).storeChanged();
    }

    static void done(int result) {
        busy = false;
        prompted = false;
        buying = null;
        afterSignIn = null;
        afterLoad = null;
        status = result;
        changed();
    }

    static int code(Exception e) {
        return e instanceof IapApiException ? ((IapApiException) e).getStatusCode() : OrderStatusCode.ORDER_STATE_FAILED;
    }

    static int failure(int code) {
        if (code == OrderStatusCode.ORDER_STATE_CANCEL) return SupportView.NONE;
        boolean unreachable = code == OrderStatusCode.ORDER_STATE_NET_ERROR || code == OrderStatusCode.ORDER_HWID_NOT_LOGIN
            || code == OrderStatusCode.ORDER_ACCOUNT_AREA_NOT_SUPPORTED || code == OrderStatusCode.ORDER_STATE_IAP_NOT_ACTIVATED
            || code < OrderStatusCode.ORDER_STATE_FAILED || code > OrderStatusCode.ORDER_STATE_CANCEL + 1000;
        return unreachable ? SupportView.OFF : SupportView.FAIL;
    }

    static boolean resolve(Activity activity, Status answer, int request) {
        if (answer == null || !answer.hasResolution()) return false;
        if (request == SIGN_IN_REQUEST) {
            if (prompted) return false;
            prompted = true;
        }
        try {
            answer.startResolutionForResult(activity, request);
            return true;
        } catch (IntentSender.SendIntentException | RuntimeException e) {
            return false;
        }
    }

    static boolean signIn(Activity activity, Exception e, String next) {
        if (code(e) != OrderStatusCode.ORDER_HWID_NOT_LOGIN || !resolve(activity, ((IapApiException) e).getStatus(), SIGN_IN_REQUEST)) return false;
        afterSignIn = next;
        return true;
    }

    static void start(Context context) {
        if (started) return;
        started = true;
        final Context app = context.getApplicationContext();
        try {
            client(app).isEnvReady().addOnSuccessListener(new OnSuccessListener<IsEnvReadyResult>() {
                public void onSuccess(IsEnvReadyResult result) {
                    owned(app, SILENT);
                }
            });
        } catch (RuntimeException e) {
            return;
        }
    }

    static void load(Context context) {
        if (pending > 0 || products.size() == TIPS.length + 1) return;
        asked = true;
        pending = 1;
        final Context app = context.getApplicationContext();
        try {
            client(app).isEnvReady().addOnSuccessListener(new OnSuccessListener<IsEnvReadyResult>() {
                public void onSuccess(IsEnvReadyResult result) {
                    pending = 2;
                    ask(app, IapClient.PriceType.IN_APP_NONCONSUMABLE, Arrays.asList(SUPPORTER));
                    ask(app, IapClient.PriceType.IN_APP_CONSUMABLE, Arrays.asList(TIPS));
                }
            }).addOnFailureListener(new OnFailureListener() {
                public void onFailure(Exception e) {
                    pending = 0;
                    loaded();
                }
            });
        } catch (RuntimeException e) {
            pending = 0;
            loaded();
            return;
        }
        changed();
    }

    static void ask(Context app, int type, List<String> ids) {
        ProductInfoReq request = new ProductInfoReq();
        request.setPriceType(type);
        request.setProductIds(ids);
        try {
            client(app).obtainProductInfo(request).addOnSuccessListener(new OnSuccessListener<ProductInfoResult>() {
                public void onSuccess(ProductInfoResult result) {
                    List<ProductInfo> list = result.getProductInfoList();
                    if (list != null) for (ProductInfo product : list) products.put(product.getProductId(), product);
                    answered();
                }
            }).addOnFailureListener(new OnFailureListener() {
                public void onFailure(Exception e) {
                    answered();
                }
            });
        } catch (RuntimeException e) {
            answered();
        }
    }

    static void answered() {
        pending = Math.max(0, pending - 1);
        if (pending == 0) loaded();
        else changed();
    }

    static void loaded() {
        String next = afterLoad;
        afterLoad = null;
        BoardView view = MainActivity.current;
        if (next == null) changed();
        else if (products.containsKey(next) && view != null) purchase(view.host, next);
        else done(SupportView.OFF);
    }

    static void buy(Activity activity, String id) {
        if (busy) return;
        busy = true;
        status = SupportView.NONE;
        if (products.containsKey(id)) purchase(activity, id);
        else ready(activity, id);
        changed();
    }

    static void restore(Activity activity) {
        if (busy) return;
        busy = true;
        status = SupportView.NONE;
        ready(activity, RESTORE);
        changed();
    }

    static void ready(final Activity activity, final String next) {
        try {
            IapClient checker = coreOffered ? client(activity) : Iap.getIapClient(activity);
            checker.isEnvReady().addOnSuccessListener(new OnSuccessListener<IsEnvReadyResult>() {
                public void onSuccess(IsEnvReadyResult result) {
                    if (next.equals(RESTORE)) {
                        owned(activity, RESTORING);
                    } else if (products.containsKey(next)) {
                        purchase(activity, next);
                    } else {
                        afterLoad = next;
                        load(activity);
                    }
                }
            }).addOnFailureListener(new OnFailureListener() {
                public void onFailure(Exception e) {
                    coreOffered = true;
                    if (!signIn(activity, e, next)) done(SupportView.OFF);
                }
            });
        } catch (RuntimeException e) {
            done(SupportView.OFF);
        }
    }

    static void purchase(final Activity activity, final String id) {
        PurchaseIntentReq request = new PurchaseIntentReq();
        request.setProductId(id);
        request.setPriceType(id.equals(SUPPORTER) ? IapClient.PriceType.IN_APP_NONCONSUMABLE : IapClient.PriceType.IN_APP_CONSUMABLE);
        buying = id;
        try {
            Iap.getIapClient(activity).createPurchaseIntent(request).addOnSuccessListener(new OnSuccessListener<PurchaseIntentResult>() {
                public void onSuccess(PurchaseIntentResult result) {
                    if (!resolve(activity, result.getStatus(), BUY_REQUEST)) done(SupportView.FAIL);
                }
            }).addOnFailureListener(new OnFailureListener() {
                public void onFailure(Exception e) {
                    if (code(e) == OrderStatusCode.ORDER_PRODUCT_OWNED) owned(activity, RECOVERING);
                    else if (!signIn(activity, e, id)) done(failure(code(e)));
                }
            });
        } catch (RuntimeException e) {
            done(SupportView.FAIL);
        }
    }

    static void result(MainActivity activity, int request, int resultCode, Intent data) {
        if (request == SIGN_IN_REQUEST) {
            String next = afterSignIn;
            afterSignIn = null;
            int code = data == null ? OrderStatusCode.ORDER_STATE_CANCEL : IapClientHelper.parseRespCodeFromIntent(data);
            if (next != null && code == OrderStatusCode.ORDER_STATE_SUCCESS) ready(activity, next);
            else done(code == OrderStatusCode.ORDER_STATE_SUCCESS || code == OrderStatusCode.ORDER_STATE_CANCEL ? SupportView.NONE : SupportView.OFF);
            return;
        }
        if (request != BUY_REQUEST) return;
        String id = buying;
        PurchaseResultInfo info = null;
        try {
            if (data != null) info = Iap.getIapClient(activity).parsePurchaseResultInfoFromIntent(data);
        } catch (RuntimeException e) {
            info = null;
        }
        int code = info == null ? OrderStatusCode.ORDER_STATE_FAILED : info.getReturnCode();
        if (code == OrderStatusCode.ORDER_STATE_SUCCESS) {
            done(deliver(activity, info.getInAppPurchaseData(), info.getInAppDataSignature(), info.getSignatureAlgorithm(), id) ? SupportView.THANKS : SupportView.FAIL);
        } else if (code == OrderStatusCode.ORDER_STATE_FAILED || code == OrderStatusCode.ORDER_STATE_DEFAULT_CODE || code == OrderStatusCode.ORDER_PRODUCT_OWNED) {
            owned(activity, RECOVERING);
        } else if (code == OrderStatusCode.ORDER_STATE_PENDING) {
            done(SupportView.WAIT);
        } else {
            done(failure(code));
        }
    }

    static void owned(Context context, int mode) {
        Owned owned = new Owned(context.getApplicationContext(), mode);
        owned.query(IapClient.PriceType.IN_APP_NONCONSUMABLE, null);
        owned.query(IapClient.PriceType.IN_APP_CONSUMABLE, null);
        owned.answered();
    }

    static final class Owned {
        final Context context;
        final int mode;
        int waiting = 1;
        boolean found;
        boolean failed;
        boolean held;

        Owned(Context context, int mode) {
            this.context = context;
            this.mode = mode;
        }

        void query(final int type, String token) {
            waiting++;
            OwnedPurchasesReq request = new OwnedPurchasesReq();
            request.setPriceType(type);
            if (token != null) request.setContinuationToken(token);
            try {
                client(context).obtainOwnedPurchases(request).addOnSuccessListener(new OnSuccessListener<OwnedPurchasesResult>() {
                    public void onSuccess(OwnedPurchasesResult result) {
                        List<String> data = result.getInAppPurchaseDataList();
                        List<String> signatures = result.getInAppSignature();
                        for (int i = 0; data != null && signatures != null && i < data.size() && i < signatures.size(); i++) {
                            if (!deliver(context, data.get(i), signatures.get(i), result.getSignatureAlgorithm(), null)) continue;
                            found = true;
                            if (type == IapClient.PriceType.IN_APP_NONCONSUMABLE) held = true;
                        }
                        String next = result.getContinuationToken();
                        if (next != null && !next.isEmpty()) query(type, next);
                        answered();
                    }
                }).addOnFailureListener(new OnFailureListener() {
                    public void onFailure(Exception e) {
                        failed = true;
                        answered();
                    }
                });
            } catch (RuntimeException e) {
                failed = true;
                answered();
            }
        }

        void answered() {
            if (--waiting > 0) return;
            boolean revoked = !failed && !held && supporter();
            if (revoked) MainActivity.prefs.edit().putBoolean("sp", false).apply();
            if (mode == SILENT) {
                if (found || revoked) changed();
            } else if (mode == RESTORING) {
                done(found || supporter() ? SupportView.THANKS : failed ? SupportView.FAIL : SupportView.NOTHING);
            } else {
                done(found ? SupportView.THANKS : SupportView.FAIL);
            }
        }
    }

    static boolean deliver(Context context, String data, String signature, String algorithm, String expected) {
        if (!verified(context, data, signature, algorithm)) return false;
        InAppPurchaseData purchase;
        try {
            purchase = new InAppPurchaseData(data);
        } catch (JSONException e) {
            return false;
        }
        String id = purchase.getProductId();
        boolean tip = Arrays.asList(TIPS).contains(id);
        String owner = purchase.getPackageName();
        if (purchase.getPurchaseState() != InAppPurchaseData.PurchaseState.PURCHASED || (!tip && !SUPPORTER.equals(id))) return false;
        if (owner != null && !owner.isEmpty() && !owner.equals(context.getPackageName())) return false;
        if (expected != null && !expected.equals(id)) return false;
        ProductInfo shown = expected == null ? null : products.get(id);
        if (shown != null && (purchase.getPrice() * PRICE_TO_MICROS != shown.getMicrosPrice() || !shown.getCurrency().equals(purchase.getCurrency()))) return false;
        if (tip) consume(context, purchase.getPurchaseToken());
        MainActivity.prefs.edit().putBoolean(tip ? "tp" : "sp", true).apply();
        return true;
    }

    static void consume(Context context, String token) {
        ConsumeOwnedPurchaseReq request = new ConsumeOwnedPurchaseReq();
        request.setPurchaseToken(token);
        try {
            client(context).consumeOwnedPurchase(request);
        } catch (RuntimeException e) {
            return;
        }
    }

    static boolean verified(Context context, String data, String signature, String algorithm) {
        String key = publicKey(context);
        if (data == null || signature == null || key.isEmpty()) return false;
        try {
            Signature check = Signature.getInstance(algorithm == null || algorithm.isEmpty() ? DEFAULT_ALGORITHM : algorithm);
            check.initVerify(KeyFactory.getInstance("RSA").generatePublic(new X509EncodedKeySpec(Base64.decode(key, Base64.DEFAULT))));
            check.update(data.getBytes(StandardCharsets.UTF_8));
            return check.verify(Base64.decode(signature, Base64.DEFAULT));
        } catch (GeneralSecurityException | IllegalArgumentException e) {
            return false;
        }
    }

    static String publicKey(Context context) {
        if (publicKey != null) return publicKey;
        publicKey = "";
        try {
            ApplicationInfo info = context.getPackageManager().getApplicationInfo(context.getPackageName(), PackageManager.GET_META_DATA);
            if (info.metaData != null) publicKey = info.metaData.getString(KEY_META, "");
        } catch (PackageManager.NameNotFoundException e) {
            publicKey = "";
        }
        return publicKey;
    }
}
