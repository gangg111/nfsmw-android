package com.nfsmw.androidevolved;

import android.content.Context;

/** Marks earlier crashes of the :game process as seen; nothing is reported anywhere. */
final class Diagnostics {
    private static final String PREFS = "nfsmw_diagnostics";

    static void acknowledgeCrashes(Context context) {
        context.getSharedPreferences(PREFS, 0).edit().putLong("crash_seen", System.currentTimeMillis()).apply();
    }

    private Diagnostics() {}
}
