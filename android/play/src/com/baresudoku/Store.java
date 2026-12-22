package com.baresudoku;

import android.app.Activity;
import android.content.Context;
import com.android.billingclient.api.AcknowledgePurchaseParams;
import com.android.billingclient.api.AcknowledgePurchaseResponseListener;
import com.android.billingclient.api.BillingClient;
import com.android.billingclient.api.BillingClientStateListener;
import com.android.billingclient.api.BillingFlowParams;
import com.android.billingclient.api.BillingResult;
import com.android.billingclient.api.ConsumeParams;
import com.android.billingclient.api.ConsumeResponseListener;
import com.android.billingclient.api.PendingPurchasesParams;
import com.android.billingclient.api.ProductDetails;
import com.android.billingclient.api.ProductDetailsResponseListener;
import com.android.billingclient.api.Purchase;
import com.android.billingclient.api.PurchasesResponseListener;
import com.android.billingclient.api.PurchasesUpdatedListener;
import com.android.billingclient.api.QueryProductDetailsParams;
import com.android.billingclient.api.QueryProductDetailsResult;
import com.android.billingclient.api.QueryPurchasesParams;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;

final class Store {
    static final String SUPPORTER = "com.baresudoku.supporter";
    static final String[] TIPS = {"com.baresudoku.tip.small", "com.baresudoku.tip.medium", "com.baresudoku.tip.large"};
    static final int SILENT = 0;
    static final int RESTORING = 1;
    static final int RECOVERING = 2;
    static final HashMap<String, ProductDetails> products = new HashMap<String, ProductDetails>();
    static final ArrayList<Connected> waiting = new ArrayList<Connected>();
    static BillingClient client;
    static boolean connecting;
    static boolean loading;
    static boolean asked;
    static boolean started;
    static boolean busy;
    static int status = SupportView.NONE;
    static String afterLoad;

    interface Connected {
        void ready(boolean ok);
    }

    static final PurchasesUpdatedListener updates = new PurchasesUpdatedListener() {
        public void onPurchasesUpdated(BillingResult result, List<Purchase> purchases) {
            int code = result.getResponseCode();
            BoardView view = MainActivity.current;
            if (code == BillingClient.BillingResponseCode.OK) {
                boolean delivered = false;
                boolean pendingPayment = false;
                if (purchases != null) {
                    for (Purchase purchase : purchases) {
                        if (purchase.getPurchaseState() == Purchase.PurchaseState.PENDING) pendingPayment = true;
                        else if (deliver(purchase)) delivered = true;
                    }
                }
                done(delivered ? SupportView.THANKS : pendingPayment ? SupportView.WAIT : SupportView.FAIL);
            } else if (code == BillingClient.BillingResponseCode.USER_CANCELED) {
                done(SupportView.NONE);
            } else if (code == BillingClient.BillingResponseCode.ITEM_ALREADY_OWNED && view != null) {
                owned(view.host, RECOVERING);
            } else {
                done(failure(code));
            }
        }
    };

    static boolean supporter() {
        return MainActivity.prefs.getBoolean("sp", false);
    }

    static boolean paid() {
        return supporter() || MainActivity.prefs.getBoolean("tp", false);
    }

    static String price(String id) {
        ProductDetails product = products.get(id);
        ProductDetails.OneTimePurchaseOfferDetails offer = product == null ? null : product.getOneTimePurchaseOfferDetails();
        return offer == null ? null : offer.getFormattedPrice();
    }

    static int shownStatus() {
        if (status != SupportView.NONE) return status;
        if (busy || loading) return SupportView.WAIT;
        if (asked && products.isEmpty()) return SupportView.OFF;
        return SupportView.NONE;
    }

    static void changed() {
        BoardView view = MainActivity.current;
        if (view instanceof SupportView) ((SupportView) view).storeChanged();
    }

    static void done(int result) {
        busy = false;
        afterLoad = null;
        status = result;
        changed();
    }

    static int failure(int code) {
        boolean unreachable = code == BillingClient.BillingResponseCode.SERVICE_UNAVAILABLE || code == BillingClient.BillingResponseCode.BILLING_UNAVAILABLE
            || code == BillingClient.BillingResponseCode.SERVICE_DISCONNECTED || code == BillingClient.BillingResponseCode.NETWORK_ERROR
            || code == BillingClient.BillingResponseCode.FEATURE_NOT_SUPPORTED || code == BillingClient.BillingResponseCode.ITEM_UNAVAILABLE
            || code == BillingClient.BillingResponseCode.DEVELOPER_ERROR;
        return unreachable ? SupportView.OFF : SupportView.FAIL;
    }

    static BillingClient client(Context context) {
        if (client == null) {
            client = BillingClient.newBuilder(context.getApplicationContext())
                .setListener(updates)
                .enablePendingPurchases(PendingPurchasesParams.newBuilder().enableOneTimeProducts().build())
                .enableAutoServiceReconnection()
                .build();
        }
        return client;
    }

    static void connect(Context context, Connected next) {
        BillingClient billing;
        try {
            billing = client(context);
            if (billing.isReady()) {
                next.ready(true);
                return;
            }
        } catch (RuntimeException e) {
            next.ready(false);
            return;
        }
        waiting.add(next);
        if (connecting) return;
        connecting = true;
        try {
            billing.startConnection(new BillingClientStateListener() {
                public void onBillingSetupFinished(BillingResult result) {
                    connected(result.getResponseCode() == BillingClient.BillingResponseCode.OK);
                }

                public void onBillingServiceDisconnected() {
                    connected(false);
                }
            });
        } catch (RuntimeException e) {
            connected(false);
        }
    }

    static void connected(boolean ok) {
        connecting = false;
        ArrayList<Connected> ready = new ArrayList<Connected>(waiting);
        waiting.clear();
        for (Connected next : ready) next.ready(ok);
    }

    static void start(Context context) {
        if (started) return;
        started = true;
        owned(context, SILENT);
    }

    static void load(Context context) {
        if (loading || products.size() == TIPS.length + 1) return;
        asked = true;
        loading = true;
        final Context app = context.getApplicationContext();
        connect(app, new Connected() {
            public void ready(boolean ok) {
                if (!ok) {
                    loaded();
                    return;
                }
                ArrayList<QueryProductDetailsParams.Product> list = new ArrayList<QueryProductDetailsParams.Product>();
                list.add(product(SUPPORTER));
                for (String tip : TIPS) list.add(product(tip));
                try {
                    client(app).queryProductDetailsAsync(QueryProductDetailsParams.newBuilder().setProductList(list).build(), new ProductDetailsResponseListener() {
                        public void onProductDetailsResponse(BillingResult result, QueryProductDetailsResult answer) {
                            if (result.getResponseCode() == BillingClient.BillingResponseCode.OK && answer != null) {
                                for (ProductDetails product : answer.getProductDetailsList()) products.put(product.getProductId(), product);
                            }
                            loaded();
                        }
                    });
                } catch (RuntimeException e) {
                    loaded();
                }
            }
        });
        changed();
    }

    static QueryProductDetailsParams.Product product(String id) {
        return QueryProductDetailsParams.Product.newBuilder().setProductId(id).setProductType(BillingClient.ProductType.INAPP).build();
    }

    static void loaded() {
        loading = false;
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
        if (products.containsKey(id)) {
            purchase(activity, id);
        } else {
            afterLoad = id;
            if (!loading) load(activity);
        }
        changed();
    }

    static void restore(Activity activity) {
        if (busy) return;
        busy = true;
        status = SupportView.NONE;
        owned(activity, RESTORING);
        changed();
    }

    static void purchase(final Activity activity, final String id) {
        connect(activity, new Connected() {
            public void ready(boolean ok) {
                ProductDetails product = products.get(id);
                if (!ok || product == null) {
                    done(SupportView.OFF);
                    return;
                }
                BillingFlowParams.ProductDetailsParams.Builder item = BillingFlowParams.ProductDetailsParams.newBuilder().setProductDetails(product);
                ProductDetails.OneTimePurchaseOfferDetails offer = product.getOneTimePurchaseOfferDetails();
                if (offer != null && offer.getOfferToken() != null) item.setOfferToken(offer.getOfferToken());
                try {
                    BillingFlowParams flow = BillingFlowParams.newBuilder().setProductDetailsParamsList(Arrays.asList(item.build())).build();
                    int code = client(activity).launchBillingFlow(activity, flow).getResponseCode();
                    if (code == BillingClient.BillingResponseCode.ITEM_ALREADY_OWNED) owned(activity, RECOVERING);
                    else if (code != BillingClient.BillingResponseCode.OK) done(failure(code));
                } catch (RuntimeException e) {
                    done(SupportView.FAIL);
                }
            }
        });
    }

    static void owned(Context context, final int mode) {
        final Context app = context.getApplicationContext();
        connect(app, new Connected() {
            public void ready(boolean ok) {
                if (!ok) {
                    finishOwned(mode, false, true);
                    return;
                }
                try {
                    client(app).queryPurchasesAsync(QueryPurchasesParams.newBuilder().setProductType(BillingClient.ProductType.INAPP).build(), new PurchasesResponseListener() {
                        public void onQueryPurchasesResponse(BillingResult result, List<Purchase> purchases) {
                            boolean found = false;
                            boolean revoked = false;
                            boolean answered = result.getResponseCode() == BillingClient.BillingResponseCode.OK && purchases != null;
                            if (answered) {
                                for (Purchase purchase : purchases) if (deliver(purchase)) found = true;
                                revoked = revokeUnless(holdsSupporter(purchases));
                            }
                            finishOwned(mode, found || (revoked && mode == SILENT), !answered);
                        }
                    });
                } catch (RuntimeException e) {
                    finishOwned(mode, false, true);
                }
            }
        });
    }

    static void finishOwned(int mode, boolean found, boolean failed) {
        if (mode == SILENT) {
            if (found) changed();
        } else if (mode == RESTORING) {
            done(found || supporter() ? SupportView.THANKS : failed ? SupportView.OFF : SupportView.NOTHING);
        } else {
            done(found ? SupportView.THANKS : SupportView.FAIL);
        }
    }

    static boolean holdsSupporter(List<Purchase> purchases) {
        for (Purchase purchase : purchases) {
            if (purchase.getPurchaseState() == Purchase.PurchaseState.PURCHASED && purchase.getProducts().contains(SUPPORTER)) return true;
        }
        return false;
    }

    static boolean revokeUnless(boolean holds) {
        if (holds || !supporter()) return false;
        MainActivity.prefs.edit().putBoolean("sp", false).apply();
        return true;
    }

    static boolean deliver(Purchase purchase) {
        if (purchase.getPurchaseState() != Purchase.PurchaseState.PURCHASED) return false;
        boolean known = false;
        for (String id : purchase.getProducts()) {
            if (SUPPORTER.equals(id)) {
                known = true;
                MainActivity.prefs.edit().putBoolean("sp", true).apply();
                if (!purchase.isAcknowledged()) acknowledge(purchase.getPurchaseToken());
            } else if (Arrays.asList(TIPS).contains(id)) {
                known = true;
                MainActivity.prefs.edit().putBoolean("tp", true).apply();
                consume(purchase.getPurchaseToken());
            }
        }
        return known;
    }

    static void acknowledge(String token) {
        if (client == null) return;
        try {
            client.acknowledgePurchase(AcknowledgePurchaseParams.newBuilder().setPurchaseToken(token).build(), new AcknowledgePurchaseResponseListener() {
                public void onAcknowledgePurchaseResponse(BillingResult result) {
                }
            });
        } catch (RuntimeException e) {
            return;
        }
    }

    static void consume(String token) {
        if (client == null) return;
        try {
            client.consumeAsync(ConsumeParams.newBuilder().setPurchaseToken(token).build(), new ConsumeResponseListener() {
                public void onConsumeResponse(BillingResult result, String consumed) {
                }
            });
        } catch (RuntimeException e) {
            return;
        }
    }
}
