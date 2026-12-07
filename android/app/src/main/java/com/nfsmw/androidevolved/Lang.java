package com.nfsmw.androidevolved;

import android.content.Context;
import android.content.SharedPreferences;
import java.util.HashMap;
import java.util.Locale;

/**
 * Launcher and touch-control texts in Spanish, English, Portuguese, Polish and the game's other languages (LangMore), chosen with the flags on the first
 * launch. The Spanish text is the key: a missing translation shows the Spanish original. The choice is
 * stored in the launcher preferences, which the :game process reads when it starts.
 */
final class Lang {
    static final String ES = "es", EN = "en", PT = "pt", PL = "pl";
    /** {code, flag, name}, in the order of the picker. */
    static final String[][] CHOICES = {{ES, "🇪🇸", "Español"}, {EN, "🇬🇧", "English"}, {PT, "🇧🇷", "Português"}, {PL, "🇵🇱", "Polski"},
            {"de", "🇩🇪", "Deutsch"}, {"fr", "🇫🇷", "Français"}, {"it", "🇮🇹", "Italiano"}, {"nl", "🇳🇱", "Nederlands"},
            {"sv", "🇸🇪", "Svenska"}, {"da", "🇩🇰", "Dansk"}, {"fi", "🇫🇮", "Suomi"}, {"ko", "🇰🇷", "한국어"}, {"zh", "🇹🇼", "繁體中文"}};
    private static final String PREFS = "nfsmw_launcher", KEY = "launcher_language";
    private static String current;
    private static final HashMap<String, String[]> TEXTS = new HashMap<>();
    private static final HashMap<String, String> POLISH = new HashMap<>();

    private Lang() {}

    private static SharedPreferences prefs(Context context) {
        return context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
    }

    /** True once the player picked a flag. */
    static boolean chosen(Context context) {
        return !prefs(context).getString(KEY, "").isEmpty();
    }

    static String code(Context context) {
        if (current == null) current = prefs(context).getString(KEY, "");
        if (current.isEmpty()) {
            // Before the choice: follow the phone, Spanish otherwise.
            String phone = Locale.getDefault().getLanguage();
            for (String[] choice : CHOICES) if (choice[0].equals(phone)) return phone;
            return ES;
        }
        return current;
    }

    static void set(Context context, String code) {
        current = code;
        prefs(context).edit().putString(KEY, code).commit();
    }

    static String name(Context context) {
        String code = code(context);
        for (String[] choice : CHOICES) if (choice[0].equals(code)) return choice[1] + "  " + choice[2];
        return code;
    }

    /** The text in the chosen language; extra arguments fill its %s / %d fields. */
    static String t(Context context, String spanish, Object... args) {
        String text = spanish;
        String code = code(context);
        if (code.equals(PL) && POLISH.containsKey(spanish)) text = POLISH.get(spanish);
        else if (!code.equals(ES)) {
            int more = java.util.Arrays.asList(LangMore.CODES).indexOf(code);
            String[] other = more < 0 ? null : LangMore.TEXTS.get(spanish);
            if (other != null) return args.length == 0 ? other[more] : String.format(Locale.ROOT, other[more], args);
            // Polish and the other languages without a translation fall back to English.
            String[] translated = TEXTS.get(spanish);
            if (translated != null) text = code.equals(PT) ? translated[1] : translated[0];
        }
        return args.length == 0 ? text : String.format(Locale.ROOT, text, args);
    }

    static String[] t(Context context, String[] spanish) {
        String[] result = new String[spanish.length];
        for (int i = 0; i < spanish.length; i++) result[i] = t(context, spanish[i]);
        return result;
    }

    private static void add(String es, String en, String pt) { TEXTS.put(es, new String[] {en, pt}); }
    private static void pl(String es, String pl) { POLISH.put(es, pl); }

    static {
        // Language picker.
        add("Elige el idioma del launcher", "Choose the launcher language", "Escolha o idioma do launcher");
        add("Idioma del launcher", "Launcher language", "Idioma do launcher");
        add("Puedes cambiarlo después en Opciones.", "You can change it later in Options.", "Você pode mudar depois em Opções.");

        // Launcher screen.
        add("PC · recompilado de forma nativa para Android", "PC · natively recompiled for Android", "PC · recompilado nativamente para Android");
        add("ARCHIVOS DEL JUEGO", "GAME FILES", "ARQUIVOS DO JOGO");
        add("JUGAR", "PLAY", "JOGAR");
        add("Permitir acceso a memoria interna/nfsmw", "Allow access to internal storage/nfsmw", "Permitir acesso ao armazenamento interno/nfsmw");
        add("OPCIONES", "OPTIONS", "OPÇÕES");
        add("OCULTAR", "HIDE", "OCULTAR");
        add("MOSTRAR", "SHOW", "MOSTRAR");
        add("Se aplican al pulsar JUGAR.", "Applied when you press PLAY.", "Aplicadas ao tocar em JOGAR.");
        add("Carpetas del juego", "Game folders", "Pastas do jogo");
        add("Faltan carpetas: %s", "Missing folders: %s", "Pastas faltando: %s");
        add(" · opcional", " · optional", " · opcional");
        add("Permite el acceso a archivos para leer memoria interna/nfsmw.",
                "Allow file access so the launcher can read internal storage/nfsmw.",
                "Permita o acesso aos arquivos para ler o armazenamento interno/nfsmw.");
        add("Memoria interna/nfsmw", "Internal storage/nfsmw", "Armazenamento interno/nfsmw");
        add("Copia los archivos de tu juego en memoria interna/nfsmw.", "Copy your game files to internal storage/nfsmw.",
                "Copie os arquivos do seu jogo para o armazenamento interno/nfsmw.");
        add("Copia los archivos de tu juego (Speed.exe y sus carpetas) dentro de:\n%s",
                "Copy your game files (Speed.exe and its folders) into:\n%s",
                "Copie os arquivos do seu jogo (Speed.exe e suas pastas) para dentro de:\n%s");
        add("Los archivos están en «%s»: mueve su contenido directamente a memoria interna/nfsmw.",
                "The files are inside \"%s\": move its contents directly into internal storage/nfsmw.",
                "Os arquivos estão em \"%s\": mova o conteúdo diretamente para o armazenamento interno/nfsmw.");
        add("Falta LANGUAGES/<idioma>.bin", "LANGUAGES/<language>.bin is missing", "Falta LANGUAGES/<idioma>.bin");
        add("Copiando los archivos del juego…", "Copying the game files…", "Copiando os arquivos do jogo…");
        add("Copiando los archivos del juego: %d%%", "Copying the game files: %d%%", "Copiando os arquivos do jogo: %d%%");
        add("No se pudieron copiar los archivos del juego: %s", "Copying the game files failed: %s", "Não foi possível copiar os arquivos do jogo: %s");
        add("Regenerar shaders", "Rebuild shaders", "Regenerar shaders");
        add("La caché gráfica se ha borrado. El próximo arranque creará una nueva.", "The graphics cache is deleted. The next start makes a new one.", "O cache gráfico foi apagado. A próxima inicialização criará um novo.");
        add("Restablecer caché gráfica", "Reset graphics cache", "Redefinir cache gráfico");
        add("El juego se cerrará. Los shaders se volverán a compilar al jugar; las partidas y los ajustes se conservan.", "The game will close. The shaders are compiled again while you play; saves and settings stay.", "O jogo será fechado. Os shaders serão compilados de novo enquanto você joga; saves e ajustes são mantidos.");
        add("No se pudo borrar la caché gráfica.", "The graphics cache could not be deleted.", "Não foi possível apagar o cache gráfico.");
        add("Driver Vulkan", "Vulkan driver", "Driver Vulkan");
        add("Del sistema", "System", "Do sistema");
        add("Probar driver", "Test driver", "Testar driver");
        add("GPU y funciones Vulkan", "GPU and Vulkan features", "GPU e recursos Vulkan");
        add("Idioma del juego", "Game language", "Idioma do jogo");
        add("Servidor online", "Online server", "Servidor online");
        add("No se encontraron idiomas en memoria interna/nfsmw/LANGUAGES.", "No languages found in internal storage/nfsmw/LANGUAGES.",
                "Nenhum idioma encontrado em armazenamento interno/nfsmw/LANGUAGES.");
        add("Aceptar", "OK", "OK");
        add("Cancelar", "Cancel", "Cancelar");
        add("Guardar", "Save", "Salvar");
        add("Restaurar", "Restore", "Restaurar");
        add("Volver", "Back", "Voltar");
        add("Carrera LAN", "LAN race", "Corrida LAN");
        add("Tu server.dll no es la versión con la que se preparó esta app, así que este teléfono no puede crear una carrera LAN. Sí puedes unirte a una que cree otro jugador. Para crearla, copia en la carpeta nfsmw el server.dll de la misma instalación de PC de donde sacaste speed.exe.",
                "Your server.dll is not the version this app was prepared with, so this phone cannot host a LAN race. You can still join one another player hosts. To host, copy into the nfsmw folder the server.dll from the same PC installation your speed.exe came from.",
                "O seu server.dll não é a versão com que este app foi preparado, então este telefone não pode criar uma corrida LAN. Você ainda pode entrar em uma criada por outro jogador. Para criar, copie para a pasta nfsmw o server.dll da mesma instalação de PC de onde veio o speed.exe.");
        add("Recomendado para tu Snapdragon: Turnip (Mesa) para Adreno 6xx/7xx si el driver del sistema va lento o con errores gráficos. PanVK no sirve para Adreno.",
                "Recommended for your Snapdragon: Turnip (Mesa) for Adreno 6xx/7xx if the system driver is slow or shows graphics glitches. PanVK does not work on Adreno.",
                "Recomendado para o seu Snapdragon: Turnip (Mesa) para Adreno 6xx/7xx se o driver do sistema estiver lento ou com erros gráficos. PanVK não funciona em Adreno.");
        add("Recomendado: el driver del sistema. Turnip para esta Adreno es experimental.",
                "Recommended: the system driver. Turnip for this Adreno is experimental.",
                "Recomendado: o driver do sistema. Turnip para esta Adreno é experimental.");
        add("Recomendado para tu GPU Mali: PanVK (Mesa) si el driver del sistema va lento o con errores gráficos. Turnip no sirve para Mali.",
                "Recommended for your Mali GPU: PanVK (Mesa) if the system driver is slow or shows graphics glitches. Turnip does not work on Mali.",
                "Recomendado para a sua GPU Mali: PanVK (Mesa) se o driver do sistema estiver lento ou com erros gráficos. Turnip não funciona em Mali.");
        add("Recomendado: el driver del sistema. PanVK en Mali-G52/G72/G76 o más antiguas es experimental, y Turnip no sirve para Mali.",
                "Recommended: the system driver. PanVK on Mali-G52/G72/G76 or older is experimental, and Turnip does not work on Mali.",
                "Recomendado: o driver do sistema. PanVK em Mali-G52/G72/G76 ou mais antigas é experimental, e Turnip não funciona em Mali.");
        add("Recomendado: el driver del sistema. No hay un driver alternativo estable para PowerVR; Turnip y PanVK no funcionan en esta GPU.",
                "Recommended: the system driver. There is no stable replacement driver for PowerVR; Turnip and PanVK do not work on this GPU.",
                "Recomendado: o driver do sistema. Não há driver alternativo estável para PowerVR; Turnip e PanVK não funcionam nesta GPU.");
        add("Recomendado: el driver del sistema. Turnip y PanVK no funcionan en las GPU Xclipse de Samsung.",
                "Recommended: the system driver. Turnip and PanVK do not work on Samsung's Xclipse GPUs.",
                "Recomendado: o driver do sistema. Turnip e PanVK não funcionam nas GPUs Xclipse da Samsung.");
        add("Recomendado: el driver del sistema.",
                "Recommended: the system driver.",
                "Recomendado: o driver do sistema.");
        add("Este driver no es para tu GPU (%s): el juego probablemente no arrancará. Elige el driver del sistema o uno hecho para tu GPU.",
                "This driver is not for your GPU (%s): the game will probably not start. Choose the system driver or one made for your GPU.",
                "Este driver não é para a sua GPU (%s): o jogo provavelmente não vai iniciar. Escolha o driver do sistema ou um feito para a sua GPU.");
        add("Ajustes para tu teléfono", "Settings for your phone", "Ajustes para o seu telefone");
        add("La GPU de este teléfono no llega a resolución nativa o al 75%: el juego va lento y el sonido se corta. ¿Usar resolución al 50%? Puedes cambiarlo después en Opciones.",
                "This phone's GPU cannot keep up at native or 75% resolution: the game runs slowly and the sound cuts out. Use 50% resolution? You can change it later in Options.",
                "A GPU deste telefone não aguenta a resolução nativa ou 75%: o jogo fica lento e o som corta. Usar resolução de 50%? Você pode mudar depois em Opções.");
        add("Usar ajustes ligeros", "Use light settings", "Usar ajustes leves");
        add("Jugar así", "Play like this", "Jogar assim");
        add("Cerrar", "Close", "Fechar");
        add("El modo online del juego (EA Nation) se conecta a este servidor de la comunidad en lugar de los servidores de EA, ya cerrados.",
                "The game's online mode (EA Nation) connects to this community server instead of EA's servers, which are closed.",
                "O modo online do jogo (EA Nation) se conecta a este servidor da comunidade em vez dos servidores da EA, já desativados.");
        add("\"%s\" no es un nombre de servidor válido.", "\"%s\" is not a valid server name.", "\"%s\" não é um nome de servidor válido.");
        add("Driver del sistema", "System driver", "Driver do sistema");
        add("Importar ZIP", "Import ZIP", "Importar ZIP");
        add("Eliminar seleccionado", "Delete selected", "Excluir selecionado");
        add("No se pudo usar el driver: %s", "The driver could not be used: %s", "Não foi possível usar o driver: %s");
        add("error al iniciar Vulkan.", "Vulkan failed to start.", "erro ao iniciar o Vulkan.");
        add("Texturas BC: ", "BC textures: ", "Texturas BC: ");
        add("en la GPU", "on the GPU", "na GPU");
        add("se convierten en la CPU", "converted on the CPU", "convertidas na CPU");
        add("Tipos de vértice sin soporte: ", "Unsupported vertex types: ", "Tipos de vértice sem suporte: ");
        add("Compatible con el juego.", "Compatible with the game.", "Compatível com o jogo.");
        add("Faltan funciones: ", "Missing features: ", "Recursos faltando: ");
        add("Prueba del driver Vulkan", "Vulkan driver test", "Teste do driver Vulkan");
        add("Usar driver del sistema", "Use system driver", "Usar driver do sistema");
        add("Jugar igualmente", "Play anyway", "Jogar mesmo assim");
        add("Diagnóstico no válido: ", "Invalid diagnostics: ", "Diagnóstico inválido: ");
        add("La prueba se cerró o fue cancelada.", "The test closed or was cancelled.", "O teste foi fechado ou cancelado.");
        add("Importando driver Vulkan…", "Importing Vulkan driver…", "Importando driver Vulkan…");
        add("Driver importado: %s. Usa Probar driver para comprobarlo.", "Driver imported: %s. Use Test driver to check it.",
                "Driver importado: %s. Use Testar driver para verificá-lo.");
        add("No se pudo importar el driver: ", "Could not import the driver: ", "Não foi possível importar o driver: ");
        add("El juego se cerró", "The game closed", "O jogo fechou");
        add("Ahora no", "Not now", "Agora não");
        add("No hay un navegador para abrir %s", "No browser available to open %s", "Não há navegador para abrir %s");

        // Game options (GameOptions).
        add("Resolución interna", "Internal resolution", "Resolução interna");
        add("Nativa · máxima calidad", "Native · best quality", "Nativa · máxima qualidade");
        add("75% · equilibrada", "75% · balanced", "75% · equilibrada");
        add("50% · máximo rendimiento", "50% · best performance", "50% · máximo desempenho");
        add("720p · adaptada a la pantalla", "720p · fitted to the screen", "720p · ajustada à tela");
        add("480p · rendimiento", "480p · performance", "480p · desempenho");
        add("360p · máximo rendimiento", "360p · best performance", "360p · máximo desempenho");
        add("Límite de FPS", "FPS limit", "Limite de FPS");
        add("30 FPS · ahorra batería", "30 FPS · saves battery", "30 FPS · economiza bateria");
        add("Sin límite", "Unlimited", "Sem limite");
        add("Pantalla panorámica", "Widescreen", "Tela panorâmica");
        add("HUD proporcional", "Proportional HUD", "HUD proporcional");
        add("HUD original estirado", "Original stretched HUD", "HUD original esticado");
        add("Minimapa", "Minimap", "Minimapa");
        add("Arriba a la izquierda", "Top left", "Superior esquerdo");
        add("Abajo a la izquierda (original)", "Bottom left (original)", "Inferior esquerdo (original)");
        add("Sincronía CPU/GPU", "CPU/GPU sync", "Sincronia CPU/GPU");
        add("Rendimiento · CPU y GPU en paralelo", "Performance · CPU and GPU in parallel", "Desempenho · CPU e GPU em paralelo");
        add("Baja latencia · menos FPS", "Low latency · fewer FPS", "Baixa latência · menos FPS");
        add("Texturas comprimidas", "Compressed textures", "Texturas comprimidas");
        add("Automático · GPU si las soporta", "Automatic · GPU if supported", "Automático · GPU se suportar");
        add("Convertir en CPU · compatibilidad", "Convert on CPU · compatibility", "Converter na CPU · compatibilidade");
        add("Mando Bluetooth/USB", "Bluetooth/USB gamepad", "Controle Bluetooth/USB");
        add("Como teclado · compatible", "As keyboard · compatible", "Como teclado · compatível");
        add("Joystick DirectInput · analógico, experimental", "DirectInput joystick · analog, experimental", "Joystick DirectInput · analógico, experimental");

        // In-game dialogs and touch controls (GameActivity, RacingControlsView).
        add("Este dispositivo no dispone de acelerómetro", "This device has no accelerometer", "Este dispositivo não tem acelerômetro");
        add("Girar inclinando el celular", "Steer by tilting the phone", "Virar inclinando o celular");
        add("Invertir dirección", "Invert direction", "Inverter direção");
        add("Sensibilidad: %s×", "Sensitivity: %s×", "Sensibilidade: %s×");
        add("Sostén el celular en tu posición de juego al aplicar. La inclinación activa izquierda/derecha; los pedales siguen siendo táctiles.",
                "Hold the phone in your playing position when applying. Tilting steers left/right; the pedals stay on the touch screen.",
                "Segure o celular na sua posição de jogo ao aplicar. A inclinação vira para a esquerda/direita; os pedais continuam na tela.");
        add("Conducción por inclinación", "Tilt steering", "Direção por inclinação");
        add("Aplicar y calibrar", "Apply and calibrate", "Aplicar e calibrar");
        add("Nombre, correo o contraseña", "Name, e-mail or password", "Nome, e-mail ou senha");
        add("Reemplazar el nombre actual", "Replace the current name", "Substituir o nome atual");
        add("Escribir en el juego", "Type in the game", "Escrever no jogo");
        add("Escribir", "Type", "Escrever");
        add("Hasta 40 caracteres: letras sin tildes, números y . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Up to 40 characters: letters without accents, digits and . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Até 40 caracteres: letras sem acentos, números e . , - _ @ + ! # $ % & * ( ) = ? / ; :");
        add("Permite acceso a archivos para leer la carpeta nfsmw de la memoria interna",
                "Allow file access to read the nfsmw folder in internal storage",
                "Permita o acesso aos arquivos para ler a pasta nfsmw do armazenamento interno");
        add("Controles del juego", "Game controls", "Controles do jogo");
        add("RESTABLECER", "RESET", "REDEFINIR");
        add("GUARDAR", "SAVE", "SALVAR");
        add("CANCELAR", "CANCEL", "CANCELAR");
        add("Opciones de controles", "Control options", "Opções de controles");
        add("Estilo: clásico / Xbox / PlayStation", "Style: classic / Xbox / PlayStation", "Estilo: clássico / Xbox / PlayStation");
        add("Guardar layout con nombre", "Save layout with a name", "Salvar layout com nome");
        add("Cargar layout personalizado", "Load custom layout", "Carregar layout personalizado");
        add("Estilo de conducción", "Driving style", "Estilo de direção");
        add("Clásico · flechas y pedales", "Classic · arrows and pedals", "Clássico · setas e pedais");
        add("Xbox · volante y A / B / X / Y", "Xbox · wheel and A / B / X / Y", "Xbox · volante e A / B / X / Y");
        add("PlayStation · volante y × / ○ / □ / △", "PlayStation · wheel and × / ○ / □ / △", "PlayStation · volante e × / ○ / □ / △");
        add("Nombre del layout", "Layout name", "Nome do layout");
        add("Guardar diseño de conducción", "Save driving layout", "Salvar layout de direção");
        add("Guardar diseño de menú", "Save menu layout", "Salvar layout de menu");
        add("Escribe un nombre", "Enter a name", "Digite um nome");
        add("Layout guardado: %s", "Layout saved: %s", "Layout salvo: %s");
        add("No se pudo guardar el layout", "The layout could not be saved", "Não foi possível salvar o layout");
        add("Todavía no hay layouts guardados para este modo", "No layouts saved for this mode yet", "Ainda não há layouts salvos para este modo");
        add("Cargar layout", "Load layout", "Carregar layout");
        add("No se pudo cargar el layout", "The layout could not be loaded", "Não foi possível carregar o layout");
        add("Sí", "Yes", "Sim");
        add("No", "No", "Não");
        add("Atrás", "Back", "Voltar");
        add("Clásico", "Classic", "Clássico");
        add("Sensibilidad", "Sensitivity", "Sensibilidade");
        add("Controles", "Controls", "Controles");
        add("Editar controles", "Edit controls", "Editar controles");
        add("Tamaño", "Size", "Tamanho");
        add("Píxeles", "Pixels", "Pixels");
        add("Visible", "Visible", "Visível");
        add("Predeterminado", "Default", "Padrão");
        add("Opciones", "Options", "Opções");
        add("Idioma", "Language", "Idioma");
        add("Restablecer", "Reset", "Restaurar");
        add("Mover la interfaz del juego", "Move game HUD", "Mover a interface do jogo");
        add("Gatillos adaptativos", "Adaptive triggers", "Gatilhos adaptativos");
        add("Vibración de gatillos", "Trigger vibration", "Vibração dos gatilhos");
        add("Vibración de empuñaduras", "Handle vibration", "Vibração das empunhaduras");
        add("Intensidad de vibración", "Vibration strength", "Intensidade da vibração");
        add("Mando + teléfono", "Controller + phone", "Controle + telefone");
        add("Teléfono", "Phone", "Telefone");
        add("Mando", "Controller", "Controle");
        add("Automática", "Auto", "Automática");
        add("Desactivada", "Off", "Desativada");
        add("Vibración", "Vibration", "Vibração");
        add("Restaurar valores predeterminados", "Restore defaults", "Restaurar padrões");
        add("Pulsa en el mando el botón para: %s", "Press the controller button for: %s", "Pressione no controle o botão para: %s");
        add("Cruceta derecha", "D-pad right", "Direcional para a direita");
        add("Cruceta izquierda", "D-pad left", "Direcional para a esquerda");
        add("Cruceta abajo", "D-pad down", "Direcional para baixo");
        add("Cruceta arriba", "D-pad up", "Direcional para cima");
        add("Triángulo", "Triangle", "Triângulo");
        add("Cuadrado", "Square", "Quadrado");
        add("Círculo", "Circle", "Círculo");
        add("Cruz", "Cross", "Xis");
        add("Ninguno", "None", "Nenhum");
        add("Acción (carrera, tienda)", "Engage (race, shop)", "Ação (corrida, loja)");
        add("Pausa", "Pause", "Pausa");
        add("Lista negra", "Blacklist", "Lista negra");
        add("Speedbreaker", "Speedbreaker", "Speedbreaker");
        add("Leer SMS", "Read SMS", "Ler SMS");
        add("Mapa del mundo", "World map", "Mapa do mundo");
        add("Mirar atrás", "Look back", "Olhar para trás");
        add("Nitro", "Nitrous", "Nitro");
        add("Subir marcha", "Shift up", "Subir marcha");
        add("Reducir marcha", "Shift down", "Reduzir marcha");
        add("Cambiar cámara", "Change camera", "Mudar câmera");
        add("Freno de mano", "Handbrake", "Freio de mão");
        add("Freno / marcha atrás", "Brake / reverse", "Freio / ré");
        add("Acelerar", "Gas", "Acelerar");
        add("Botones del mando", "Controller buttons", "Botões do controle");
        add("Escala de flujo", "Flow scale", "Escala de fluxo");
        add("Modo rendimiento", "Performance mode", "Modo desempenho");
        add("Falta Lossless.dll", "No Lossless.dll", "Falta Lossless.dll");
        add("Generación de fotogramas", "Frame generation", "Geração de quadros");
        add("Abajo a la derecha", "Bottom right", "Inferior direito");
        add("Abajo a la izquierda", "Bottom left", "Inferior esquerdo");
        add("Arriba a la derecha", "Top right", "Superior direito");
        add("Esquina de la telemetría", "Telemetry corner", "Canto da telemetria");
        add("En una línea", "One line", "Em uma linha");
        add("Apilada", "Stacked", "Empilhada");
        add("Disposición de la telemetría", "Telemetry layout", "Disposição da telemetria");
        add("Completa", "Full", "Completa");
        add("Temperaturas", "Temperatures", "Temperaturas");
        add("Telemetría", "Telemetry", "Telemetria");
        add("Apagado", "Off", "Desligado");
        add("Automático", "Automatic", "Automático");
        add("Turbo de GPU", "GPU turbo", "Turbo da GPU");
    }

    static {
        // Polish.
        pl("Elige el idioma del launcher", "Wybierz język launchera");
        pl("Idioma del launcher", "Język launchera");
        pl("Puedes cambiarlo después en Opciones.", "Możesz go później zmienić w Opcjach.");
        pl("PC · recompilado de forma nativa para Android", "PC · natywnie przekompilowany na Androida");
        pl("ARCHIVOS DEL JUEGO", "PLIKI GRY");
        pl("JUGAR", "GRAJ");
        pl("Permitir acceso a memoria interna/nfsmw", "Zezwól na dostęp do pamięci wewnętrznej/nfsmw");
        pl("OPCIONES", "OPCJE");
        pl("OCULTAR", "UKRYJ");
        pl("MOSTRAR", "POKAŻ");
        pl("Se aplican al pulsar JUGAR.", "Zostaną zastosowane po naciśnięciu GRAJ.");
        pl("Carpetas del juego", "Foldery gry");
        pl("Faltan carpetas: %s", "Brakuje folderów: %s");
        pl(" · opcional", " · opcjonalny");
        pl("Permite el acceso a archivos para leer memoria interna/nfsmw.", "Zezwól na dostęp do plików, aby odczytać pamięć wewnętrzną/nfsmw.");
        pl("Memoria interna/nfsmw", "Pamięć wewnętrzna/nfsmw");
        pl("Copia los archivos de tu juego en memoria interna/nfsmw.", "Skopiuj pliki swojej gry do pamięci wewnętrznej/nfsmw.");
        pl("Copia los archivos de tu juego (Speed.exe y sus carpetas) dentro de:\n%s", "Skopiuj pliki swojej gry (Speed.exe i jego foldery) do:\n%s");
        pl("Los archivos están en «%s»: mueve su contenido directamente a memoria interna/nfsmw.",
                "Pliki są w „%s”: przenieś jego zawartość bezpośrednio do pamięci wewnętrznej/nfsmw.");
        pl("Falta LANGUAGES/<idioma>.bin", "Brakuje LANGUAGES/<język>.bin");
        pl("Copiando los archivos del juego…", "Kopiowanie plików gry…");
        pl("Copiando los archivos del juego: %d%%", "Kopiowanie plików gry: %d%%");
        pl("No se pudieron copiar los archivos del juego: %s", "Nie udało się skopiować plików gry: %s");
        pl("Regenerar shaders", "Skompiluj shadery od nowa");
        pl("La caché gráfica se ha borrado. El próximo arranque creará una nueva.", "Pamięć grafiki została usunięta. Następne uruchomienie utworzy nową.");
        pl("Restablecer caché gráfica", "Wyczyść pamięć grafiki");
        pl("El juego se cerrará. Los shaders se volverán a compilar al jugar; las partidas y los ajustes se conservan.", "Gra się zamknie. Shadery skompilują się od nowa podczas gry; zapisy i ustawienia zostaną.");
        pl("No se pudo borrar la caché gráfica.", "Nie udało się usunąć pamięci grafiki.");
        pl("Driver Vulkan", "Sterownik Vulkan");
        pl("Del sistema", "Systemowy");
        pl("Probar driver", "Testuj sterownik");
        pl("GPU y funciones Vulkan", "GPU i funkcje Vulkan");
        pl("Idioma del juego", "Język gry");
        pl("Servidor online", "Serwer online");
        pl("No se encontraron idiomas en memoria interna/nfsmw/LANGUAGES.", "Nie znaleziono języków w pamięci wewnętrznej/nfsmw/LANGUAGES.");
        pl("Aceptar", "OK");
        pl("Cancelar", "Anuluj");
        pl("Guardar", "Zapisz");
        pl("Restaurar", "Przywróć");
        pl("Volver", "Wstecz");
        pl("Carrera LAN", "Wyścig LAN");
        pl("Tu server.dll no es la versión con la que se preparó esta app, así que este teléfono no puede crear una carrera LAN. Sí puedes unirte a una que cree otro jugador. Para crearla, copia en la carpeta nfsmw el server.dll de la misma instalación de PC de donde sacaste speed.exe.",
                "Twój server.dll to nie ta wersja, z którą przygotowano tę aplikację, więc ten telefon nie może założyć wyścigu LAN. Możesz dołączyć do wyścigu założonego przez innego gracza. Żeby go założyć, skopiuj do folderu nfsmw server.dll z tej samej instalacji na PC, z której pochodzi speed.exe.");
        pl("Recomendado para tu Snapdragon: Turnip (Mesa) para Adreno 6xx/7xx si el driver del sistema va lento o con errores gráficos. PanVK no sirve para Adreno.",
                "Zalecany dla Twojego Snapdragona: Turnip (Mesa) dla Adreno 6xx/7xx, jeśli sterownik systemowy działa wolno albo z błędami grafiki. PanVK nie działa na Adreno.");
        pl("Recomendado: el driver del sistema. Turnip para esta Adreno es experimental.",
                "Zalecany: sterownik systemowy. Turnip dla tego Adreno jest eksperymentalny.");
        pl("Recomendado para tu GPU Mali: PanVK (Mesa) si el driver del sistema va lento o con errores gráficos. Turnip no sirve para Mali.",
                "Zalecany dla Twojego GPU Mali: PanVK (Mesa), jeśli sterownik systemowy działa wolno albo z błędami grafiki. Turnip nie działa na Mali.");
        pl("Recomendado: el driver del sistema. PanVK en Mali-G52/G72/G76 o más antiguas es experimental, y Turnip no sirve para Mali.",
                "Zalecany: sterownik systemowy. PanVK na Mali-G52/G72/G76 i starszych jest eksperymentalny, a Turnip nie działa na Mali.");
        pl("Recomendado: el driver del sistema. No hay un driver alternativo estable para PowerVR; Turnip y PanVK no funcionan en esta GPU.",
                "Zalecany: sterownik systemowy. Dla PowerVR nie ma stabilnego zamiennika, a Turnip i PanVK nie działają na tym GPU.");
        pl("Recomendado: el driver del sistema. Turnip y PanVK no funcionan en las GPU Xclipse de Samsung.",
                "Zalecany: sterownik systemowy. Turnip i PanVK nie działają na GPU Xclipse Samsunga.");
        pl("Recomendado: el driver del sistema.", "Zalecany: sterownik systemowy.");
        pl("Este driver no es para tu GPU (%s): el juego probablemente no arrancará. Elige el driver del sistema o uno hecho para tu GPU.",
                "Ten sterownik nie jest dla Twojego GPU (%s): gra najpewniej się nie uruchomi. Wybierz sterownik systemowy albo przeznaczony dla Twojego GPU.");
        pl("Ajustes para tu teléfono", "Ustawienia dla Twojego telefonu");
        pl("La GPU de este teléfono no llega a resolución nativa o al 75%: el juego va lento y el sonido se corta. ¿Usar resolución al 50%? Puedes cambiarlo después en Opciones.",
                "GPU tego telefonu nie nadąża w rozdzielczości natywnej ani 75%: gra zwalnia, a dźwięk się rwie. Użyć rozdzielczości 50%? Możesz to później zmienić w Opcjach.");
        pl("Usar ajustes ligeros", "Użyj lekkich ustawień");
        pl("Jugar así", "Graj tak");
        pl("Cerrar", "Zamknij");
        pl("El modo online del juego (EA Nation) se conecta a este servidor de la comunidad en lugar de los servidores de EA, ya cerrados.",
                "Tryb online gry (EA Nation) łączy się z tym serwerem społeczności zamiast z zamkniętymi już serwerami EA.");
        pl("\"%s\" no es un nombre de servidor válido.", "„%s” to nieprawidłowa nazwa serwera.");
        pl("Driver del sistema", "Sterownik systemowy");
        pl("Importar ZIP", "Importuj ZIP");
        pl("Eliminar seleccionado", "Usuń zaznaczony");
        pl("No se pudo usar el driver: %s", "Nie udało się użyć sterownika: %s");
        pl("error al iniciar Vulkan.", "błąd uruchamiania Vulkana.");
        pl("Texturas BC: ", "Tekstury BC: ");
        pl("en la GPU", "na GPU");
        pl("se convierten en la CPU", "konwertowane na CPU");
        pl("Tipos de vértice sin soporte: ", "Nieobsługiwane typy wierzchołków: ");
        pl("Compatible con el juego.", "Zgodny z grą.");
        pl("Faltan funciones: ", "Brakujące funkcje: ");
        pl("Prueba del driver Vulkan", "Test sterownika Vulkan");
        pl("Usar driver del sistema", "Użyj sterownika systemowego");
        pl("Jugar igualmente", "Graj mimo to");
        pl("Diagnóstico no válido: ", "Nieprawidłowa diagnostyka: ");
        pl("La prueba se cerró o fue cancelada.", "Test został zamknięty albo anulowany.");
        pl("Importando driver Vulkan…", "Importuję sterownik Vulkan…");
        pl("Driver importado: %s. Usa Probar driver para comprobarlo.", "Zaimportowano sterownik: %s. Sprawdź go przyciskiem Testuj sterownik.");
        pl("No se pudo importar el driver: ", "Nie udało się zaimportować sterownika: ");
        pl("El juego se cerró", "Gra została zamknięta");
        pl("Ahora no", "Nie teraz");
        pl("No hay un navegador para abrir %s", "Brak przeglądarki do otwarcia %s");

        pl("Resolución interna", "Rozdzielczość wewnętrzna");
        pl("Nativa · máxima calidad", "Natywna · najlepsza jakość");
        pl("75% · equilibrada", "75% · zrównoważona");
        pl("50% · máximo rendimiento", "50% · największa wydajność");
        pl("720p · adaptada a la pantalla", "720p · dopasowana do ekranu");
        pl("480p · rendimiento", "480p · wydajność");
        pl("360p · máximo rendimiento", "360p · największa wydajność");
        pl("Límite de FPS", "Limit FPS");
        pl("30 FPS · ahorra batería", "30 FPS · oszczędza baterię");
        pl("Sin límite", "Bez limitu");
        pl("Pantalla panorámica", "Panoramiczny ekran");
        pl("HUD proporcional", "Proporcjonalny HUD");
        pl("HUD original estirado", "Oryginalny rozciągnięty HUD");
        pl("Minimapa", "Minimapa");
        pl("Arriba a la izquierda", "Lewy górny róg");
        pl("Abajo a la izquierda (original)", "Lewy dolny róg (oryginał)");
        pl("Sincronía CPU/GPU", "Synchronizacja CPU/GPU");
        pl("Rendimiento · CPU y GPU en paralelo", "Wydajność · CPU i GPU równolegle");
        pl("Baja latencia · menos FPS", "Niskie opóźnienie · mniej FPS");
        pl("Texturas comprimidas", "Tekstury skompresowane");
        pl("Automático · GPU si las soporta", "Automatycznie · GPU, jeśli je obsługuje");
        pl("Convertir en CPU · compatibilidad", "Konwersja na CPU · zgodność");
        pl("Mando Bluetooth/USB", "Pad Bluetooth/USB");
        pl("Como teclado · compatible", "Jako klawiatura · zgodny");
        pl("Joystick DirectInput · analógico, experimental", "Joystick DirectInput · analogowy, eksperymentalny");

        pl("Este dispositivo no dispone de acelerómetro", "To urządzenie nie ma akcelerometru");
        pl("Girar inclinando el celular", "Skręcaj, przechylając telefon");
        pl("Invertir dirección", "Odwróć kierunek");
        pl("Sensibilidad: %s×", "Czułość: %s×");
        pl("Conducción por inclinación", "Sterowanie przechyleniem");
        pl("Aplicar y calibrar", "Zastosuj i skalibruj");
        pl("Nombre, correo o contraseña", "Nazwa, e-mail albo hasło");
        pl("Reemplazar el nombre actual", "Zastąp obecną nazwę");
        pl("Escribir en el juego", "Pisz w grze");
        pl("Escribir", "Pisz");
        pl("Hasta 40 caracteres: letras sin tildes, números y . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Do 40 znaków: litery bez polskich znaków, cyfry oraz . , - _ @ + ! # $ % & * ( ) = ? / ; :");
        pl("Permite acceso a archivos para leer la carpeta nfsmw de la memoria interna",
                "Zezwól na dostęp do plików, aby odczytać folder nfsmw w pamięci wewnętrznej");
        pl("Controles del juego", "Sterowanie gry");
        pl("RESTABLECER", "DOMYŚLNE");
        pl("GUARDAR", "ZAPISZ");
        pl("CANCELAR", "ANULUJ");
        pl("Opciones de controles", "Opcje sterowania");
        pl("Guardar layout con nombre", "Zapisz układ pod nazwą");
        pl("Cargar layout personalizado", "Wczytaj własny układ");
        pl("Estilo de conducción", "Styl sterowania");
        pl("Nombre del layout", "Nazwa układu");
        pl("Guardar diseño de conducción", "Zapisz układ do jazdy");
        pl("Guardar diseño de menú", "Zapisz układ do menu");
        pl("Escribe un nombre", "Wpisz nazwę");
        pl("Layout guardado: %s", "Zapisano układ: %s");
        pl("No se pudo guardar el layout", "Nie udało się zapisać układu");
        pl("Todavía no hay layouts guardados para este modo", "Nie ma jeszcze zapisanych układów dla tego trybu");
        pl("Cargar layout", "Wczytaj układ");
        pl("No se pudo cargar el layout", "Nie udało się wczytać układu");
        pl("Sí", "Tak");
        pl("No", "Nie");
        pl("Atrás", "Powrót");
        pl("Clásico", "Klasyczny");
        pl("Sensibilidad", "Czułość");
        pl("Controles", "Sterowanie");
        pl("Editar controles", "Edytuj sterowanie");
        pl("Tamaño", "Rozmiar");
        pl("Píxeles", "Piksele");
        pl("Visible", "Widoczny");
        pl("Predeterminado", "Domyślne");
        pl("Opciones", "Opcje");
        pl("Idioma", "Język");
        pl("Restablecer", "Przywróć");
        pl("Mover la interfaz del juego", "Przesuń interfejs gry");
        pl("Gatillos adaptativos", "Adaptacyjne spusty");
        pl("Vibración de gatillos", "Wibracje spustów");
        pl("Vibración de empuñaduras", "Wibracje rączek");
        pl("Intensidad de vibración", "Siła wibracji");
        pl("Mando + teléfono", "Kontroler + telefon");
        pl("Teléfono", "Telefon");
        pl("Mando", "Kontroler");
        pl("Automática", "Automatycznie");
        pl("Desactivada", "Wyłączone");
        pl("Vibración", "Wibracje");
        pl("Restaurar valores predeterminados", "Przywróć domyślne");
        pl("Pulsa en el mando el botón para: %s", "Naciśnij na padzie przycisk dla: %s");
        pl("Cruceta derecha", "Krzyżak w prawo");
        pl("Cruceta izquierda", "Krzyżak w lewo");
        pl("Cruceta abajo", "Krzyżak w dół");
        pl("Cruceta arriba", "Krzyżak w górę");
        pl("Triángulo", "Trójkąt");
        pl("Cuadrado", "Kwadrat");
        pl("Círculo", "Kółko");
        pl("Cruz", "Krzyżyk");
        pl("Ninguno", "Brak");
        pl("Acción (carrera, tienda)", "Akcja (wyścig, sklep)");
        pl("Pausa", "Pauza");
        pl("Lista negra", "Czarna lista");
        pl("Speedbreaker", "Speedbreaker");
        pl("Leer SMS", "Czytaj SMS");
        pl("Mapa del mundo", "Mapa świata");
        pl("Mirar atrás", "Widok wstecz");
        pl("Nitro", "Nitro");
        pl("Subir marcha", "Bieg wyżej");
        pl("Reducir marcha", "Bieg niżej");
        pl("Cambiar cámara", "Zmiana kamery");
        pl("Freno de mano", "Hamulec ręczny");
        pl("Freno / marcha atrás", "Hamulec / wsteczny");
        pl("Acelerar", "Gaz");
        pl("Botones del mando", "Przyciski pada");
        pl("Escala de flujo", "Skala przepływu");
        pl("Modo rendimiento", "Tryb wydajności");
        pl("Falta Lossless.dll", "Brak Lossless.dll");
        pl("Generación de fotogramas", "Generator klatek");
        pl("Abajo a la derecha", "Prawy dolny");
        pl("Abajo a la izquierda", "Lewy dolny");
        pl("Arriba a la derecha", "Prawy górny");
        pl("Esquina de la telemetría", "Róg telemetrii");
        pl("En una línea", "Jedna linia");
        pl("Apilada", "Kolumna");
        pl("Disposición de la telemetría", "Układ telemetrii");
        pl("Completa", "Pełna");
        pl("Temperaturas", "Temperatury");
        pl("Telemetría", "Telemetria");
        pl("Apagado", "Wyłączone");
        pl("Automático", "Automatyczne");
        pl("Turbo de GPU", "Turbo GPU");
    }
}
