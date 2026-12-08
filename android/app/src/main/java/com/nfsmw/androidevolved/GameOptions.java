package com.nfsmw.androidevolved;

import android.content.Context;
import android.content.SharedPreferences;

/**
 * Launcher options. GameActivity reads them when the game process starts and hands them to the native
 * runtime before the guest boots; changing one takes effect on the next JUGAR.
 */
final class GameOptions {
    static final class Option {
        final String key, title, defaultValue;
        final String[] values, labels;
        Option(String key, String title, String defaultValue, String[] values, String[] labels) {
            this.key = key; this.title = title; this.defaultValue = defaultValue; this.values = values; this.labels = labels;
        }
        String label(String value) {
            for (int i = 0; i < values.length; i++) if (values[i].equals(value)) return labels[i];
            return value;
        }
    }

    static final String RESOLUTION = "resolution", FPS = "fps", WIDESCREEN = "widescreen", LATENCY = "latency",
            TEXTURES = "textures", MINIMAP = "minimap", LANGUAGE = "language", GAMEPAD = "gamepad";

    static final Option[] ALL = {
            new Option(RESOLUTION, "Resolución interna", "75",
                    new String[] {"100", "75", "50", "720", "480", "360"},
                    new String[] {"Nativa · máxima calidad", "75% · equilibrada", "50% · máximo rendimiento",
                            "720p · adaptada a la pantalla", "480p · rendimiento", "360p · máximo rendimiento"}),
            new Option(FPS, "Límite de FPS", "60",
                    new String[] {"30", "60", "90", "120", "0"},
                    new String[] {"30 FPS · ahorra batería", "60 FPS", "90 FPS", "120 FPS", "Sin límite"}),
            new Option(WIDESCREEN, "Pantalla panorámica", "on",
                    new String[] {"on", "off"},
                    new String[] {"HUD proporcional", "HUD original estirado"}),
            new Option(MINIMAP, "Minimapa", "top",
                    new String[] {"top", "bottom"},
                    new String[] {"Arriba a la izquierda", "Abajo a la izquierda (original)"}),
            new Option(LATENCY, "Sincronía CPU/GPU", "2",
                    new String[] {"2", "1"},
                    new String[] {"Rendimiento · CPU y GPU en paralelo", "Baja latencia · menos FPS"}),
            new Option(TEXTURES, "Texturas comprimidas", "auto",
                    new String[] {"auto", "cpu"},
                    new String[] {"Automático · GPU si las soporta", "Convertir en CPU · compatibilidad"}),
            new Option(GAMEPAD, "Mando Bluetooth/USB", "keys",
                    new String[] {"keys", "directinput"},
                    new String[] {"Como teclado · compatible", "Joystick DirectInput · analógico, experimental"}),
    };

    private static final String PREFS = "nfsmw_game";

    private GameOptions() {}

    static SharedPreferences prefs(Context context) {
        return context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
    }

    static Option find(String key) {
        for (Option o : ALL) if (o.key.equals(key)) return o;
        throw new IllegalArgumentException(key);
    }

    static String get(Context context, String key) {
        Option o = find(key);
        String value = prefs(context).getString(key, defaultValue(o));
        for (String allowed : o.values) if (allowed.equals(value)) return value;
        return defaultValue(o);
    }

    // SoCs whose GPU cannot run the game at 75-100% resolution: PowerVR BXM/GE83xx,
    // Mali-G52/G57 MC1-2, Adreno 610/613/619. Moto g54 reports (MT6855) showed lag and
    // audio cuts at native resolution; a Galaxy A22 (MT6769, Mali-G52 MC2) holds 43-44 FPS in an
    // MW race at 75% and reaches 60 only at 50%.
    static final String[] WEAK_GPU_SOCS = {"MT6855", "MT6765", "MT6762", "MT6768", "MT6769", "MT6785",
            "MT6789", "MT6833", "MT6835", "T606", "T612", "T616", "T618", "UMS9230", "SC9863", "SM6225", "SM4350",
            "SM4450", "SM6115"};

    static boolean weakGpu() {
        if (android.os.Build.VERSION.SDK_INT < 31) return false;
        String soc = android.os.Build.SOC_MODEL == null ? "" : android.os.Build.SOC_MODEL.toUpperCase(java.util.Locale.ROOT);
        for (String model : WEAK_GPU_SOCS) if (soc.contains(model)) return true;
        return false;
    }

    /** The value an option has until the player picks one. The private builds start straight in the
     *  game, without the launcher that offers lighter settings, so a weak GPU starts at 50% here. */
    static String defaultValue(Option o) {
        return o.key.equals(RESOLUTION) && weakGpu() ? "50" : o.defaultValue;
    }

    static void set(Context context, String key, String value) {
        prefs(context).edit().putString(key, value).apply();
    }

    static final String ONLINE_SERVER = "online_server", DEFAULT_ONLINE_SERVER = "eahub.eu";

    /** EA Nation replacement server: the game's *.ea.com hosts resolve to this name or IPv4 address. */
    static String onlineServer(Context context) {
        String value = prefs(context).getString(ONLINE_SERVER, DEFAULT_ONLINE_SERVER);
        return validServer(value) ? value : DEFAULT_ONLINE_SERVER;
    }

    static boolean validServer(String value) {
        return value != null && value.length() <= 253 && value.matches("[A-Za-z0-9]([A-Za-z0-9-]*[A-Za-z0-9])?(\\.[A-Za-z0-9]([A-Za-z0-9-]*[A-Za-z0-9])?)*");
    }

    /** The game's language folder name (LANGUAGES/<file>.bin) chosen in the launcher. Until the player picks
     *  one: the language baked in by the builder (R.string.nfs_game_language), else the phone's, when the
     *  game folder has it; English, else Spanish, otherwise. */
    static String language(Context context) {
        String saved = prefs(context).getString(LANGUAGE, null);
        if (saved != null) return saved;
        java.io.File root = new java.io.File(android.os.Environment.getExternalStorageDirectory(), "nfsmw");
        String baked = context.getString(R.string.nfs_game_language);
        if (!baked.isEmpty() && hasLanguage(root, baked)) return baked;
        String[][] phone = {{"es", "Spanish"}, {"en", "English"}, {"fr", "French"}, {"de", "German"}, {"it", "Italian"},
                {"nl", "Dutch"}, {"sv", "Swedish"}, {"da", "Danish"}, {"fi", "Finnish"}, {"pl", "Polish"}, {"ko", "Korean"},
                {"zh", "Chinese"}};
        String code = java.util.Locale.getDefault().getLanguage();
        for (String[] language : phone) if (language[0].equals(code) && hasLanguage(root, language[1])) return language[1];
        return hasLanguage(root, "English") ? "English" : "Spanish";
    }

    private static boolean hasLanguage(java.io.File root, String name) {
        return new java.io.File(root, "LANGUAGES/" + name + ".bin").isFile();
    }

    /** Render size for the selected resolution on a display of width × height (landscape). */
    static int[] renderSize(Context context, int width, int height) {
        String value = get(context, RESOLUTION);
        if (value.equals("720") || value.equals("480") || value.equals("360")) {
            int renderHeight = Integer.parseInt(value);
            return new int[] {Math.round((width * (float) renderHeight / height) / 2f) * 2, renderHeight};
        }
        float scale = Integer.parseInt(value) / 100f;
        return new int[] {Math.round(width * scale / 2f) * 2, Math.round(height * scale / 2f) * 2};
    }
}
