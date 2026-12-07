package com.nfsmw.androidevolved;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.os.Process;
import java.io.File;
import java.util.List;

/**
 * DXVK's pipeline cache (configurePipelineCache() in main.cpp: <cache dir>/dxvk), and nothing else: the
 * shaders are compiled again while playing, saves and settings stay. A launcher option, as in the U2 port.
 * The :game process is stopped first, because DXVK keeps the cache file open and would write it back.
 * Unlike U2, the old cache is deleted rather than kept as a backup next to the new one.
 */
final class GraphicsCache {
    static final String DIRECTORY = "dxvk";   // keep in sync with configurePipelineCache() in main.cpp

    private GraphicsCache() {}

    static void prompt(Activity activity) {
        new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Lang.t(activity, "Restablecer caché gráfica"))
                .setMessage(Lang.t(activity, "El juego se cerrará. Los shaders se volverán a compilar al jugar; las partidas y los ajustes se conservan."))
                .setNegativeButton(Lang.t(activity, "Cancelar"), null)
                .setPositiveButton(Lang.t(activity, "Restablecer"), (dialog, which) -> reset(activity)).show();
    }

    private static void reset(Activity activity) {
        ActivityManager manager = (ActivityManager) activity.getSystemService(Activity.ACTIVITY_SERVICE);
        List<ActivityManager.RunningAppProcessInfo> running = manager != null ? manager.getRunningAppProcesses() : null;
        if (running != null) for (ActivityManager.RunningAppProcessInfo process : running)
            if (process.uid == Process.myUid() && process.processName.equals(activity.getPackageName() + ":game"))
                Process.killProcess(process.pid);
        boolean cleared = delete(new File(activity.getCacheDir(), DIRECTORY));
        new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Lang.t(activity, "Restablecer caché gráfica"))
                .setMessage(Lang.t(activity, cleared ? "La caché gráfica se ha borrado. El próximo arranque creará una nueva."
                        : "No se pudo borrar la caché gráfica."))
                .setPositiveButton(Lang.t(activity, "Aceptar"), null).show();
    }

    private static boolean delete(File file) {
        File[] children = file.listFiles();
        boolean ok = true;
        if (children != null) for (File child : children) ok &= delete(child);
        return (file.delete() || !file.exists()) && ok;
    }
}
