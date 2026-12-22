package com.baresudoku;

import com.google.android.gms.tasks.Task;
import com.google.android.play.core.review.ReviewInfo;
import com.google.android.play.core.review.ReviewManager;
import com.google.android.play.core.review.ReviewManagerFactory;

final class InAppReview {
    static void ask(final MainActivity host) {
        if (host.isFinishing()) return;
        final ReviewManager manager = ReviewManagerFactory.create(host);
        manager.requestReviewFlow().addOnCompleteListener(new com.google.android.gms.tasks.OnCompleteListener<ReviewInfo>() {
            public void onComplete(Task<ReviewInfo> request) {
                if (!request.isSuccessful() || host.isFinishing()) return;
                manager.launchReviewFlow(host, request.getResult());
            }
        });
    }
}
