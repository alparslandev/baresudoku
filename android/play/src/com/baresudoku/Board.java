package com.baresudoku;

import android.app.Activity;
import android.util.Log;
import com.google.android.gms.games.AuthenticationResult;
import com.google.android.gms.games.GamesSignInClient;
import com.google.android.gms.games.PlayGames;
import com.google.android.gms.games.PlayGamesSdk;
import com.google.android.gms.tasks.OnCompleteListener;
import com.google.android.gms.tasks.Task;

final class Board {
    static final int REQUEST = 41;
    static final int[] TABLES = {R.string.board_level1, R.string.board_level2, R.string.board_level3, R.string.board_level4, R.string.board_level5};
    static final int[] FASTEST_BELIEVABLE_SECONDS = {1, 1, 1, 1, 180};
    static boolean started;

    interface Signed {
        void done(boolean ok);
    }

    static boolean ready(Activity host) {
        if (host.getString(R.string.game_services_project_id).trim().isEmpty()) return false;
        for (int table : TABLES) if (host.getString(table).trim().isEmpty()) return false;
        return true;
    }

    static void start(Activity host) {
        if (started || !ready(host)) return;
        PlayGamesSdk.initialize(host.getApplicationContext());
        started = true;
        signedIn(host, false, null);
    }

    static void signedIn(final Activity host, final boolean ask, final Signed after) {
        final GamesSignInClient client = PlayGames.getGamesSignInClient(host);
        client.isAuthenticated().addOnCompleteListener(new OnCompleteListener<AuthenticationResult>() {
            public void onComplete(Task<AuthenticationResult> task) {
                if (authenticated(task)) {
                    if (after != null) after.done(true);
                } else if (ask) {
                    client.signIn().addOnCompleteListener(new OnCompleteListener<AuthenticationResult>() {
                        public void onComplete(Task<AuthenticationResult> signed) {
                            boolean ok = authenticated(signed);
                            if (!ok) Log.i("baresudoku", "[board:signin] oturum açılmadı");
                            if (after != null) after.done(ok);
                        }
                    });
                } else if (after != null) {
                    after.done(false);
                }
            }
        });
    }

    static boolean authenticated(Task<AuthenticationResult> task) {
        return task.isSuccessful() && task.getResult() != null && task.getResult().isAuthenticated();
    }

    static void open(final Activity host) {
        if (!started) return;
        signedIn(host, true, new Signed() {
            public void done(boolean ok) {
                if (!ok) return;
                PlayGames.getLeaderboardsClient(host).getAllLeaderboardsIntent().addOnCompleteListener(new OnCompleteListener<android.content.Intent>() {
                    public void onComplete(Task<android.content.Intent> task) {
                        if (task.isSuccessful() && task.getResult() != null) host.startActivityForResult(task.getResult(), REQUEST);
                        else Log.i("baresudoku", "[board:open] tablo açılamadı");
                    }
                });
            }
        });
    }

    static void post(final Activity host, final int level, final int seconds) {
        if (!started || level < 0 || level >= TABLES.length || seconds < FASTEST_BELIEVABLE_SECONDS[level]) return;
        signedIn(host, false, new Signed() {
            public void done(boolean ok) {
                if (ok) PlayGames.getLeaderboardsClient(host).submitScore(host.getString(TABLES[level]), seconds * 1000L);
            }
        });
    }
}
