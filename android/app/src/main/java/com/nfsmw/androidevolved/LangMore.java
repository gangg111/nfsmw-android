package com.nfsmw.androidevolved;

import java.util.HashMap;

/**
 * The other languages the game itself offers (LANGUAGES/*.bin): German, French, Italian, Dutch, Swedish,
 * Danish, Finnish, Korean and Chinese (traditional, as the game's Chinese.bin). Keyed by the Spanish text
 * like Lang; the columns follow {@link #CODES}. A text missing here falls back to English.
 */
final class LangMore {
    static final String[] CODES = {"de", "fr", "it", "nl", "sv", "da", "fi", "ko", "zh"};
    static final HashMap<String, String[]> TEXTS = new HashMap<>();

    private LangMore() {}

    private static void x(String es, String de, String fr, String it, String nl, String sv, String da, String fi, String ko, String zh) {
        TEXTS.put(es, new String[] {de, fr, it, nl, sv, da, fi, ko, zh});
    }

    static {
        // Language picker.
        x("Elige el idioma del launcher", "Sprache des Launchers wählen", "Choisis la langue du launcher", "Scegli la lingua del launcher", "Kies de taal van de launcher", "Välj språk för launchern", "Vælg launcherens sprog", "Valitse käynnistimen kieli", "런처 언어를 선택하세요", "選擇啟動器語言");
        x("Idioma del launcher", "Sprache des Launchers", "Langue du launcher", "Lingua del launcher", "Taal van de launcher", "Launcherns språk", "Launcherens sprog", "Käynnistimen kieli", "런처 언어", "啟動器語言");
        x("Puedes cambiarlo después en Opciones.", "Du kannst sie später in den Optionen ändern.", "Tu pourras la changer plus tard dans les Options.", "Puoi cambiarla più tardi in Opzioni.", "Je kunt dit later wijzigen in Opties.", "Du kan ändra det senare under Alternativ.", "Du kan ændre det senere under Indstillinger.", "Voit vaihtaa sen myöhemmin Asetuksista.", "나중에 옵션에서 변경할 수 있습니다.", "之後可以在選項中更改。");

        // Launcher screen.
        x("PC · recompilado de forma nativa para Android", "PC · nativ für Android neu kompiliert", "PC · recompilé nativement pour Android", "PC · ricompilato in modo nativo per Android", "PC · native gehercompileerd voor Android", "PC · nativt omkompilerat för Android", "PC · nativt genkompileret til Android", "PC · käännetty natiivisti Androidille", "PC · Android용 네이티브 재컴파일", "PC · 原生重新編譯至 Android");
        x("ARCHIVOS DEL JUEGO", "SPIELDATEIEN", "FICHIERS DU JEU", "FILE DEL GIOCO", "SPELBESTANDEN", "SPELFILER", "SPILFILER", "PELIN TIEDOSTOT", "게임 파일", "遊戲檔案");
        x("JUGAR", "SPIELEN", "JOUER", "GIOCA", "SPELEN", "SPELA", "SPIL", "PELAA", "플레이", "開始遊戲");
        x("Permitir acceso a memoria interna/nfsmw", "Zugriff auf interner Speicher/nfsmw erlauben", "Autoriser l'accès à stockage interne/nfsmw", "Consenti l'accesso a memoria interna/nfsmw", "Toegang tot interne opslag/nfsmw toestaan", "Tillåt åtkomst till intern lagring/nfsmw", "Tillad adgang til intern lagerplads/nfsmw", "Salli pääsy sisäiseen tallennustilaan/nfsmw", "내부 저장소/nfsmw 접근 허용", "允許存取內部儲存空間/nfsmw");
        x("OPCIONES", "OPTIONEN", "OPTIONS", "OPZIONI", "OPTIES", "ALTERNATIV", "INDSTILLINGER", "ASETUKSET", "옵션", "選項");
        x("OCULTAR", "AUSBLENDEN", "MASQUER", "NASCONDI", "VERBERGEN", "DÖLJ", "SKJUL", "PIILOTA", "숨기기", "隱藏");
        x("MOSTRAR", "ANZEIGEN", "AFFICHER", "MOSTRA", "TONEN", "VISA", "VIS", "NÄYTÄ", "표시", "顯示");
        x("Se aplican al pulsar JUGAR.", "Werden beim Drücken von SPIELEN übernommen.", "Appliquées en appuyant sur JOUER.", "Applicate premendo GIOCA.", "Worden toegepast bij SPELEN.", "Tillämpas när du trycker på SPELA.", "Anvendes, når du trykker på SPIL.", "Otetaan käyttöön, kun painat PELAA.", "플레이를 누르면 적용됩니다.", "按下開始遊戲時套用。");
        x("Carpetas del juego", "Spielordner", "Dossiers du jeu", "Cartelle del gioco", "Spelmappen", "Spelmappar", "Spilmapper", "Pelin kansiot", "게임 폴더", "遊戲資料夾");
        x("Faltan carpetas: %s", "Fehlende Ordner: %s", "Dossiers manquants : %s", "Cartelle mancanti: %s", "Ontbrekende mappen: %s", "Mappar saknas: %s", "Manglende mapper: %s", "Puuttuvat kansiot: %s", "누락된 폴더: %s", "缺少資料夾：%s");
        x(" · opcional", " · optional", " · facultatif", " · opzionale", " · optioneel", " · valfri", " · valgfri", " · valinnainen", " · 선택 사항", " · 選用");
        x("Permite el acceso a archivos para leer memoria interna/nfsmw.", "Erlaube den Dateizugriff, damit interner Speicher/nfsmw gelesen werden kann.", "Autorise l'accès aux fichiers pour lire stockage interne/nfsmw.", "Consenti l'accesso ai file per leggere memoria interna/nfsmw.", "Sta bestandstoegang toe om interne opslag/nfsmw te lezen.", "Tillåt filåtkomst så att intern lagring/nfsmw kan läsas.", "Tillad filadgang, så intern lagerplads/nfsmw kan læses.", "Salli tiedostojen käyttö, jotta sisäinen tallennustila/nfsmw voidaan lukea.", "내부 저장소/nfsmw를 읽을 수 있도록 파일 접근을 허용하세요.", "請允許檔案存取，以讀取內部儲存空間/nfsmw。");
        x("Memoria interna/nfsmw", "Interner Speicher/nfsmw", "Stockage interne/nfsmw", "Memoria interna/nfsmw", "Interne opslag/nfsmw", "Intern lagring/nfsmw", "Intern lagerplads/nfsmw", "Sisäinen tallennustila/nfsmw", "내부 저장소/nfsmw", "內部儲存空間/nfsmw");
        x("Copia los archivos de tu juego en memoria interna/nfsmw.", "Kopiere deine Spieldateien nach interner Speicher/nfsmw.", "Copie les fichiers de ton jeu dans stockage interne/nfsmw.", "Copia i file del tuo gioco in memoria interna/nfsmw.", "Kopieer je spelbestanden naar interne opslag/nfsmw.", "Kopiera dina spelfiler till intern lagring/nfsmw.", "Kopiér dine spilfiler til intern lagerplads/nfsmw.", "Kopioi pelisi tiedostot sisäiseen tallennustilaan/nfsmw.", "게임 파일을 내부 저장소/nfsmw에 복사하세요.", "請將遊戲檔案複製到內部儲存空間/nfsmw。");
        x("Copia los archivos de tu juego (Speed.exe y sus carpetas) dentro de:\n%s", "Kopiere deine Spieldateien (Speed.exe und seine Ordner) nach:\n%s", "Copie les fichiers de ton jeu (Speed.exe et ses dossiers) dans :\n%s", "Copia i file del tuo gioco (Speed.exe e le sue cartelle) in:\n%s", "Kopieer je spelbestanden (Speed.exe en de mappen ervan) naar:\n%s", "Kopiera dina spelfiler (Speed.exe och dess mappar) till:\n%s", "Kopiér dine spilfiler (Speed.exe og dens mapper) til:\n%s", "Kopioi pelisi tiedostot (Speed.exe ja sen kansiot) kohteeseen:\n%s", "게임 파일(Speed.exe와 그 폴더)을 다음 위치에 복사하세요:\n%s", "請將遊戲檔案（Speed.exe 及其資料夾）複製到：\n%s");
        x("Los archivos están en «%s»: mueve su contenido directamente a memoria interna/nfsmw.", "Die Dateien liegen in „%s“: Verschiebe den Inhalt direkt nach interner Speicher/nfsmw.", "Les fichiers sont dans « %s » : déplace son contenu directement dans stockage interne/nfsmw.", "I file sono in «%s»: sposta il contenuto direttamente in memoria interna/nfsmw.", "De bestanden staan in \"%s\": verplaats de inhoud direct naar interne opslag/nfsmw.", "Filerna ligger i \"%s\": flytta innehållet direkt till intern lagring/nfsmw.", "Filerne ligger i \"%s\": flyt indholdet direkte til intern lagerplads/nfsmw.", "Tiedostot ovat kansiossa \"%s\": siirrä sen sisältö suoraan sisäiseen tallennustilaan/nfsmw.", "파일이 \"%s\" 안에 있습니다. 내용을 내부 저장소/nfsmw로 바로 옮기세요.", "檔案位於「%s」中：請將其內容直接移到內部儲存空間/nfsmw。");
        x("Falta LANGUAGES/<idioma>.bin", "LANGUAGES/<Sprache>.bin fehlt", "LANGUAGES/<langue>.bin manquant", "Manca LANGUAGES/<lingua>.bin", "LANGUAGES/<taal>.bin ontbreekt", "LANGUAGES/<språk>.bin saknas", "LANGUAGES/<sprog>.bin mangler", "LANGUAGES/<kieli>.bin puuttuu", "LANGUAGES/<언어>.bin 없음", "缺少 LANGUAGES/<語言>.bin");
        x("Copiando los archivos del juego…", "Spieldateien werden kopiert…", "Copie des fichiers du jeu…", "Copia dei file del gioco…", "Spelbestanden kopiëren…", "Kopierar spelfilerna…", "Kopierer spilfilerne…", "Kopioidaan pelin tiedostoja…", "게임 파일 복사 중…", "正在複製遊戲檔案…");
        x("Copiando los archivos del juego: %d%%", "Spieldateien werden kopiert: %d%%", "Copie des fichiers du jeu : %d%%", "Copia dei file del gioco: %d%%", "Spelbestanden kopiëren: %d%%", "Kopierar spelfilerna: %d%%", "Kopierer spilfilerne: %d%%", "Kopioidaan pelin tiedostoja: %d%%", "게임 파일 복사 중: %d%%", "正在複製遊戲檔案：%d%%");
        x("No se pudieron copiar los archivos del juego: %s", "Spieldateien konnten nicht kopiert werden: %s", "Impossible de copier les fichiers du jeu : %s", "Impossibile copiare i file del gioco: %s", "Spelbestanden konden niet worden gekopieerd: %s", "Det gick inte att kopiera spelfilerna: %s", "Spilfilerne kunne ikke kopieres: %s", "Pelin tiedostojen kopiointi epäonnistui: %s", "게임 파일을 복사하지 못했습니다: %s", "無法複製遊戲檔案：%s");
        x("Regenerar shaders", "Shader neu erstellen", "Recompiler les shaders", "Rigenera gli shader", "Shaders opnieuw bouwen", "Bygg om shaders", "Genopbyg shaders", "Käännä varjostimet uudelleen", "셰이더 다시 만들기", "重新產生著色器");
        x("La caché gráfica se ha borrado. El próximo arranque creará una nueva.", "Der Grafik-Cache wurde gelöscht. Der nächste Start legt einen neuen an.", "Le cache graphique a été supprimé. Le prochain lancement en créera un nouveau.", "La cache grafica è stata eliminata. Il prossimo avvio ne creerà una nuova.", "De grafische cache is verwijderd. De volgende start maakt een nieuwe.", "Grafikcachen har tagits bort. Nästa start skapar en ny.", "Grafikcachen er slettet. Næste start opretter en ny.", "Grafiikkavälimuisti poistettiin. Seuraava käynnistys luo uuden.", "그래픽 캐시를 삭제했습니다. 다음 실행 때 새로 만들어집니다.", "圖形快取已刪除。下次啟動時會建立新的快取。");
        x("Restablecer caché gráfica", "Grafik-Cache zurücksetzen", "Réinitialiser le cache graphique", "Reimposta cache grafica", "Grafische cache wissen", "Återställ grafikcache", "Nulstil grafikcache", "Tyhjennä grafiikkavälimuisti", "그래픽 캐시 초기화", "重設圖形快取");
        x("El juego se cerrará. Los shaders se volverán a compilar al jugar; las partidas y los ajustes se conservan.", "Das Spiel wird beendet. Die Shader werden beim Spielen neu kompiliert; Spielstände und Einstellungen bleiben.", "Le jeu va se fermer. Les shaders seront recompilés pendant que vous jouez ; sauvegardes et réglages sont conservés.", "Il gioco si chiuderà. Gli shader verranno ricompilati mentre giochi; salvataggi e impostazioni restano.", "Het spel wordt gesloten. De shaders worden tijdens het spelen opnieuw gecompileerd; opslagen en instellingen blijven.", "Spelet stängs. Shaders kompileras om medan du spelar; sparfiler och inställningar finns kvar.", "Spillet lukkes. Shaderne kompileres igen, mens du spiller; gemte spil og indstillinger bevares.", "Peli suljetaan. Varjostimet käännetään uudelleen pelatessa; tallennukset ja asetukset säilyvät.", "게임이 종료됩니다. 셰이더는 플레이 중에 다시 컴파일되며, 저장 데이터와 설정은 유지됩니다.", "遊戲將會關閉。著色器會在遊玩時重新編譯，存檔與設定都會保留。");
        x("No se pudo borrar la caché gráfica.", "Der Grafik-Cache konnte nicht gelöscht werden.", "Impossible de supprimer le cache graphique.", "Impossibile eliminare la cache grafica.", "De grafische cache kon niet worden verwijderd.", "Grafikcachen kunde inte tas bort.", "Grafikcachen kunne ikke slettes.", "Grafiikkavälimuistia ei voitu poistaa.", "그래픽 캐시를 삭제하지 못했습니다.", "無法刪除圖形快取。");
        x("Driver Vulkan", "Vulkan-Treiber", "Pilote Vulkan", "Driver Vulkan", "Vulkan-driver", "Vulkan-drivrutin", "Vulkan-driver", "Vulkan-ajuri", "Vulkan 드라이버", "Vulkan 驅動程式");
        x("Del sistema", "System", "Système", "Di sistema", "Systeem", "System", "System", "Järjestelmä", "시스템", "系統");
        x("Probar driver", "Treiber testen", "Tester le pilote", "Prova driver", "Driver testen", "Testa drivrutin", "Test driver", "Testaa ajuri", "드라이버 테스트", "測試驅動程式");
        x("GPU y funciones Vulkan", "GPU und Vulkan-Funktionen", "GPU et fonctions Vulkan", "GPU e funzioni Vulkan", "GPU en Vulkan-functies", "GPU och Vulkan-funktioner", "GPU og Vulkan-funktioner", "GPU ja Vulkan-ominaisuudet", "GPU 및 Vulkan 기능", "GPU 與 Vulkan 功能");
        x("Idioma del juego", "Spielsprache", "Langue du jeu", "Lingua del gioco", "Spieltaal", "Spelets språk", "Spillets sprog", "Pelin kieli", "게임 언어", "遊戲語言");
        x("Servidor online", "Online-Server", "Serveur en ligne", "Server online", "Onlineserver", "Onlineserver", "Onlineserver", "Verkkopalvelin", "온라인 서버", "線上伺服器");
        x("No se encontraron idiomas en memoria interna/nfsmw/LANGUAGES.", "Keine Sprachen in interner Speicher/nfsmw/LANGUAGES gefunden.", "Aucune langue trouvée dans stockage interne/nfsmw/LANGUAGES.", "Nessuna lingua trovata in memoria interna/nfsmw/LANGUAGES.", "Geen talen gevonden in interne opslag/nfsmw/LANGUAGES.", "Inga språk hittades i intern lagring/nfsmw/LANGUAGES.", "Ingen sprog fundet i intern lagerplads/nfsmw/LANGUAGES.", "Kieliä ei löytynyt kohteesta sisäinen tallennustila/nfsmw/LANGUAGES.", "내부 저장소/nfsmw/LANGUAGES에서 언어를 찾을 수 없습니다.", "在內部儲存空間/nfsmw/LANGUAGES 中找不到語言。");
        x("Aceptar", "OK", "OK", "OK", "OK", "OK", "OK", "OK", "확인", "確定");
        x("Cancelar", "Abbrechen", "Annuler", "Annulla", "Annuleren", "Avbryt", "Annuller", "Peruuta", "취소", "取消");
        x("Guardar", "Speichern", "Enregistrer", "Salva", "Opslaan", "Spara", "Gem", "Tallenna", "저장", "儲存");
        x("Restaurar", "Wiederherstellen", "Restaurer", "Ripristina", "Herstellen", "Återställ", "Gendan", "Palauta", "복원", "還原");
        x("Volver", "Zurück", "Retour", "Indietro", "Terug", "Tillbaka", "Tilbage", "Takaisin", "돌아가기", "返回");
        x("Carrera LAN", "LAN-Rennen", "Course LAN", "Gara LAN", "LAN-race", "LAN-lopp", "LAN-løb", "LAN-kisa", "LAN 레이스", "區域網路賽車");
        x("Tu server.dll no es la versión con la que se preparó esta app, así que este teléfono no puede crear una carrera LAN. Sí puedes unirte a una que cree otro jugador. Para crearla, copia en la carpeta nfsmw el server.dll de la misma instalación de PC de donde sacaste speed.exe.",
                "Deine server.dll ist nicht die Version, mit der diese App vorbereitet wurde, daher kann dieses Telefon kein LAN-Rennen erstellen. Du kannst aber einem Rennen eines anderen Spielers beitreten. Um eines zu erstellen, kopiere die server.dll aus derselben PC-Installation, aus der deine speed.exe stammt, in den Ordner nfsmw.",
                "Ton server.dll n'est pas la version avec laquelle cette app a été préparée, ce téléphone ne peut donc pas créer de course LAN. Tu peux quand même rejoindre celle d'un autre joueur. Pour en créer une, copie dans le dossier nfsmw le server.dll de la même installation PC que ton speed.exe.",
                "Il tuo server.dll non è la versione con cui è stata preparata questa app, quindi questo telefono non può creare una gara LAN. Puoi comunque unirti a una creata da un altro giocatore. Per crearla, copia nella cartella nfsmw il server.dll della stessa installazione PC da cui proviene speed.exe.",
                "Je server.dll is niet de versie waarmee deze app is voorbereid, dus deze telefoon kan geen LAN-race starten. Je kunt wel meedoen aan een race van een andere speler. Om er een te starten, kopieer je de server.dll uit dezelfde pc-installatie als je speed.exe naar de map nfsmw.",
                "Din server.dll är inte den version som appen förbereddes med, så den här telefonen kan inte skapa ett LAN-lopp. Du kan fortfarande gå med i ett som en annan spelare skapar. För att skapa ett, kopiera server.dll från samma PC-installation som din speed.exe till mappen nfsmw.",
                "Din server.dll er ikke den version, appen blev forberedt med, så denne telefon kan ikke oprette et LAN-løb. Du kan stadig deltage i et, som en anden spiller opretter. For at oprette et skal du kopiere server.dll fra den samme pc-installation som din speed.exe til mappen nfsmw.",
                "server.dll-tiedostosi ei ole se versio, jolla tämä sovellus valmisteltiin, joten tämä puhelin ei voi luoda LAN-kisaa. Voit silti liittyä toisen pelaajan luomaan kisaan. Luodaksesi kisan kopioi nfsmw-kansioon server.dll samasta PC-asennuksesta, josta speed.exe on peräisin.",
                "server.dll이 이 앱을 준비할 때 사용한 버전이 아니어서 이 휴대폰에서는 LAN 레이스를 만들 수 없습니다. 다른 플레이어가 만든 레이스에는 참가할 수 있습니다. 레이스를 만들려면 speed.exe를 가져온 같은 PC 설치본의 server.dll을 nfsmw 폴더에 복사하세요.",
                "你的 server.dll 不是準備此應用程式時使用的版本，所以這支手機無法建立區域網路賽車。你仍可加入其他玩家建立的比賽。若要建立比賽，請將與 speed.exe 同一個 PC 安裝中的 server.dll 複製到 nfsmw 資料夾。");
        x("Recomendado para tu Snapdragon: Turnip (Mesa) para Adreno 6xx/7xx si el driver del sistema va lento o con errores gráficos. PanVK no sirve para Adreno.",
                "Empfohlen für deinen Snapdragon: Turnip (Mesa) für Adreno 6xx/7xx, wenn der Systemtreiber langsam ist oder Grafikfehler zeigt. PanVK funktioniert nicht auf Adreno.",
                "Recommandé pour ton Snapdragon : Turnip (Mesa) pour Adreno 6xx/7xx si le pilote système est lent ou affiche des erreurs graphiques. PanVK ne fonctionne pas sur Adreno.",
                "Consigliato per il tuo Snapdragon: Turnip (Mesa) per Adreno 6xx/7xx se il driver di sistema è lento o ha errori grafici. PanVK non funziona su Adreno.",
                "Aanbevolen voor je Snapdragon: Turnip (Mesa) voor Adreno 6xx/7xx als de systeemdriver traag is of grafische fouten geeft. PanVK werkt niet op Adreno.",
                "Rekommenderas för din Snapdragon: Turnip (Mesa) för Adreno 6xx/7xx om systemets drivrutin är långsam eller ger grafikfel. PanVK fungerar inte på Adreno.",
                "Anbefalet til din Snapdragon: Turnip (Mesa) til Adreno 6xx/7xx, hvis systemdriveren er langsom eller giver grafikfejl. PanVK virker ikke på Adreno.",
                "Suositus Snapdragonillesi: Turnip (Mesa) Adreno 6xx/7xx -piireille, jos järjestelmän ajuri on hidas tai näyttää grafiikkavirheitä. PanVK ei toimi Adrenolla.",
                "Snapdragon 권장: 시스템 드라이버가 느리거나 그래픽 오류가 있으면 Adreno 6xx/7xx용 Turnip(Mesa). PanVK는 Adreno에서 작동하지 않습니다.",
                "建議你的 Snapdragon 使用：若系統驅動程式緩慢或有畫面錯誤，請用適用 Adreno 6xx/7xx 的 Turnip (Mesa)。PanVK 不支援 Adreno。");
        x("Recomendado: el driver del sistema. Turnip para esta Adreno es experimental.", "Empfohlen: der Systemtreiber. Turnip ist für diese Adreno experimentell.", "Recommandé : le pilote système. Turnip pour cette Adreno est expérimental.", "Consigliato: il driver di sistema. Turnip per questa Adreno è sperimentale.", "Aanbevolen: de systeemdriver. Turnip voor deze Adreno is experimenteel.", "Rekommenderas: systemets drivrutin. Turnip för denna Adreno är experimentell.", "Anbefalet: systemdriveren. Turnip til denne Adreno er eksperimentel.", "Suositus: järjestelmän ajuri. Turnip tälle Adrenolle on kokeellinen.", "권장: 시스템 드라이버. 이 Adreno용 Turnip은 실험적입니다.", "建議：系統驅動程式。此 Adreno 的 Turnip 為實驗性質。");
        x("Recomendado para tu GPU Mali: PanVK (Mesa) si el driver del sistema va lento o con errores gráficos. Turnip no sirve para Mali.",
                "Empfohlen für deine Mali-GPU: PanVK (Mesa), wenn der Systemtreiber langsam ist oder Grafikfehler zeigt. Turnip funktioniert nicht auf Mali.",
                "Recommandé pour ton GPU Mali : PanVK (Mesa) si le pilote système est lent ou affiche des erreurs graphiques. Turnip ne fonctionne pas sur Mali.",
                "Consigliato per la tua GPU Mali: PanVK (Mesa) se il driver di sistema è lento o ha errori grafici. Turnip non funziona su Mali.",
                "Aanbevolen voor je Mali-GPU: PanVK (Mesa) als de systeemdriver traag is of grafische fouten geeft. Turnip werkt niet op Mali.",
                "Rekommenderas för din Mali-GPU: PanVK (Mesa) om systemets drivrutin är långsam eller ger grafikfel. Turnip fungerar inte på Mali.",
                "Anbefalet til din Mali-GPU: PanVK (Mesa), hvis systemdriveren er langsom eller giver grafikfejl. Turnip virker ikke på Mali.",
                "Suositus Mali-GPU:llesi: PanVK (Mesa), jos järjestelmän ajuri on hidas tai näyttää grafiikkavirheitä. Turnip ei toimi Malilla.",
                "Mali GPU 권장: 시스템 드라이버가 느리거나 그래픽 오류가 있으면 PanVK(Mesa). Turnip은 Mali에서 작동하지 않습니다.",
                "建議你的 Mali GPU 使用：若系統驅動程式緩慢或有畫面錯誤，請用 PanVK (Mesa)。Turnip 不支援 Mali。");
        x("Recomendado: el driver del sistema. PanVK en Mali-G52/G72/G76 o más antiguas es experimental, y Turnip no sirve para Mali.",
                "Empfohlen: der Systemtreiber. PanVK auf Mali-G52/G72/G76 oder älter ist experimentell, und Turnip funktioniert nicht auf Mali.",
                "Recommandé : le pilote système. PanVK sur Mali-G52/G72/G76 ou plus anciens est expérimental, et Turnip ne fonctionne pas sur Mali.",
                "Consigliato: il driver di sistema. PanVK su Mali-G52/G72/G76 o precedenti è sperimentale, e Turnip non funziona su Mali.",
                "Aanbevolen: de systeemdriver. PanVK op Mali-G52/G72/G76 of ouder is experimenteel, en Turnip werkt niet op Mali.",
                "Rekommenderas: systemets drivrutin. PanVK på Mali-G52/G72/G76 eller äldre är experimentell, och Turnip fungerar inte på Mali.",
                "Anbefalet: systemdriveren. PanVK på Mali-G52/G72/G76 eller ældre er eksperimentel, og Turnip virker ikke på Mali.",
                "Suositus: järjestelmän ajuri. PanVK on kokeellinen Mali-G52/G72/G76- ja vanhemmilla piireillä, eikä Turnip toimi Malilla.",
                "권장: 시스템 드라이버. Mali-G52/G72/G76 이하의 PanVK는 실험적이며, Turnip은 Mali에서 작동하지 않습니다.",
                "建議：系統驅動程式。PanVK 在 Mali-G52/G72/G76 或更舊的 GPU 上為實驗性質，且 Turnip 不支援 Mali。");
        x("Recomendado: el driver del sistema. No hay un driver alternativo estable para PowerVR; Turnip y PanVK no funcionan en esta GPU.",
                "Empfohlen: der Systemtreiber. Für PowerVR gibt es keinen stabilen Ersatztreiber; Turnip und PanVK funktionieren auf dieser GPU nicht.",
                "Recommandé : le pilote système. Il n'existe pas de pilote de remplacement stable pour PowerVR ; Turnip et PanVK ne fonctionnent pas sur ce GPU.",
                "Consigliato: il driver di sistema. Non esiste un driver alternativo stabile per PowerVR; Turnip e PanVK non funzionano su questa GPU.",
                "Aanbevolen: de systeemdriver. Er is geen stabiele vervangende driver voor PowerVR; Turnip en PanVK werken niet op deze GPU.",
                "Rekommenderas: systemets drivrutin. Det finns ingen stabil ersättningsdrivrutin för PowerVR; Turnip och PanVK fungerar inte på denna GPU.",
                "Anbefalet: systemdriveren. Der findes ingen stabil erstatningsdriver til PowerVR; Turnip og PanVK virker ikke på denne GPU.",
                "Suositus: järjestelmän ajuri. PowerVR:lle ei ole vakaata korvaavaa ajuria; Turnip ja PanVK eivät toimi tällä GPU:lla.",
                "권장: 시스템 드라이버. PowerVR용 안정적인 대체 드라이버가 없으며, Turnip과 PanVK는 이 GPU에서 작동하지 않습니다.",
                "建議：系統驅動程式。PowerVR 沒有穩定的替代驅動程式；Turnip 與 PanVK 無法在此 GPU 上運作。");
        x("Recomendado: el driver del sistema. Turnip y PanVK no funcionan en las GPU Xclipse de Samsung.",
                "Empfohlen: der Systemtreiber. Turnip und PanVK funktionieren nicht auf Samsungs Xclipse-GPUs.",
                "Recommandé : le pilote système. Turnip et PanVK ne fonctionnent pas sur les GPU Xclipse de Samsung.",
                "Consigliato: il driver di sistema. Turnip e PanVK non funzionano sulle GPU Xclipse di Samsung.",
                "Aanbevolen: de systeemdriver. Turnip en PanVK werken niet op de Xclipse-GPU's van Samsung.",
                "Rekommenderas: systemets drivrutin. Turnip och PanVK fungerar inte på Samsungs Xclipse-GPU:er.",
                "Anbefalet: systemdriveren. Turnip og PanVK virker ikke på Samsungs Xclipse-GPU'er.",
                "Suositus: järjestelmän ajuri. Turnip ja PanVK eivät toimi Samsungin Xclipse-GPU:illa.",
                "권장: 시스템 드라이버. Turnip과 PanVK는 삼성 Xclipse GPU에서 작동하지 않습니다.",
                "建議：系統驅動程式。Turnip 與 PanVK 無法在三星 Xclipse GPU 上運作。");
        x("Recomendado: el driver del sistema.", "Empfohlen: der Systemtreiber.", "Recommandé : le pilote système.", "Consigliato: il driver di sistema.", "Aanbevolen: de systeemdriver.", "Rekommenderas: systemets drivrutin.", "Anbefalet: systemdriveren.", "Suositus: järjestelmän ajuri.", "권장: 시스템 드라이버.", "建議：系統驅動程式。");
        x("Este driver no es para tu GPU (%s): el juego probablemente no arrancará. Elige el driver del sistema o uno hecho para tu GPU.",
                "Dieser Treiber ist nicht für deine GPU (%s): Das Spiel startet wahrscheinlich nicht. Wähle den Systemtreiber oder einen für deine GPU.",
                "Ce pilote n'est pas fait pour ton GPU (%s) : le jeu ne démarrera probablement pas. Choisis le pilote système ou un pilote prévu pour ton GPU.",
                "Questo driver non è per la tua GPU (%s): probabilmente il gioco non si avvierà. Scegli il driver di sistema o uno fatto per la tua GPU.",
                "Deze driver is niet voor je GPU (%s): het spel start waarschijnlijk niet. Kies de systeemdriver of een driver voor je GPU.",
                "Den här drivrutinen är inte för din GPU (%s): spelet startar troligen inte. Välj systemets drivrutin eller en som är gjord för din GPU.",
                "Denne driver er ikke til din GPU (%s): spillet starter sandsynligvis ikke. Vælg systemdriveren eller en, der er lavet til din GPU.",
                "Tämä ajuri ei ole GPU:llesi (%s): peli ei todennäköisesti käynnisty. Valitse järjestelmän ajuri tai GPU:llesi tehty ajuri.",
                "이 드라이버는 이 GPU(%s)용이 아닙니다. 게임이 시작되지 않을 수 있습니다. 시스템 드라이버나 이 GPU용 드라이버를 선택하세요.",
                "此驅動程式不適用於你的 GPU（%s）：遊戲可能無法啟動。請選擇系統驅動程式或為你的 GPU 製作的驅動程式。");
        x("Ajustes para tu teléfono", "Einstellungen für dein Telefon", "Réglages pour ton téléphone", "Impostazioni per il tuo telefono", "Instellingen voor je telefoon", "Inställningar för din telefon", "Indstillinger til din telefon", "Asetukset puhelimellesi", "휴대폰 맞춤 설정", "適合你手機的設定");
        x("La GPU de este teléfono no llega a resolución nativa o al 75%: el juego va lento y el sonido se corta. ¿Usar resolución al 50%? Puedes cambiarlo después en Opciones.",
                "Die GPU dieses Telefons schafft keine native oder 75-%-Auflösung: Das Spiel läuft langsam und der Ton bricht ab. 50-%-Auflösung verwenden? Du kannst das später in den Optionen ändern.",
                "Le GPU de ce téléphone ne suit pas en résolution native ou à 75 % : le jeu rame et le son se coupe. Utiliser la résolution à 50 % ? Tu pourras changer cela plus tard dans les Options.",
                "La GPU di questo telefono non regge la risoluzione nativa o al 75%: il gioco va lento e l'audio si interrompe. Usare la risoluzione al 50%? Puoi cambiarla più tardi in Opzioni.",
                "De GPU van deze telefoon houdt de native of 75%-resolutie niet bij: het spel loopt traag en het geluid valt weg. 50%-resolutie gebruiken? Je kunt dit later wijzigen in Opties.",
                "Telefonens GPU klarar inte inbyggd eller 75 % upplösning: spelet går långsamt och ljudet hackar. Använda 50 % upplösning? Du kan ändra det senare under Alternativ.",
                "Telefonens GPU kan ikke følge med i indbygget eller 75 % opløsning: spillet kører langsomt, og lyden hakker. Brug 50 % opløsning? Du kan ændre det senere under Indstillinger.",
                "Tämän puhelimen GPU ei jaksa natiivia tai 75 %:n tarkkuutta: peli hidastelee ja ääni katkeilee. Käytetäänkö 50 %:n tarkkuutta? Voit vaihtaa sen myöhemmin Asetuksista.",
                "이 휴대폰의 GPU는 기본 또는 75% 해상도를 감당하지 못해 게임이 느려지고 소리가 끊깁니다. 50% 해상도를 사용할까요? 나중에 옵션에서 변경할 수 있습니다.",
                "這支手機的 GPU 跟不上原生或 75% 解析度：遊戲會變慢，聲音會中斷。要使用 50% 解析度嗎？之後可以在選項中更改。");
        x("Usar ajustes ligeros", "Leichte Einstellungen verwenden", "Utiliser des réglages légers", "Usa impostazioni leggere", "Lichte instellingen gebruiken", "Använd lätta inställningar", "Brug lette indstillinger", "Käytä kevyitä asetuksia", "가벼운 설정 사용", "使用輕量設定");
        x("Jugar así", "So spielen", "Jouer ainsi", "Gioca così", "Zo spelen", "Spela så här", "Spil sådan", "Pelaa näin", "이대로 플레이", "直接遊玩");
        x("Cerrar", "Schließen", "Fermer", "Chiudi", "Sluiten", "Stäng", "Luk", "Sulje", "닫기", "關閉");
        x("El modo online del juego (EA Nation) se conecta a este servidor de la comunidad en lugar de los servidores de EA, ya cerrados.",
                "Der Onlinemodus des Spiels (EA Nation) verbindet sich mit diesem Community-Server statt mit den bereits abgeschalteten EA-Servern.",
                "Le mode en ligne du jeu (EA Nation) se connecte à ce serveur communautaire au lieu des serveurs d'EA, déjà fermés.",
                "La modalità online del gioco (EA Nation) si collega a questo server della community invece che ai server EA, ormai chiusi.",
                "De onlinemodus van het spel (EA Nation) maakt verbinding met deze communityserver in plaats van met de gesloten servers van EA.",
                "Spelets onlineläge (EA Nation) ansluter till denna communityserver i stället för EA:s nedlagda servrar.",
                "Spillets onlinetilstand (EA Nation) forbinder til denne fællesskabsserver i stedet for EA's lukkede servere.",
                "Pelin verkkotila (EA Nation) yhdistää tähän yhteisöpalvelimeen EA:n jo suljettujen palvelimien sijaan.",
                "게임의 온라인 모드(EA Nation)는 이미 종료된 EA 서버 대신 이 커뮤니티 서버에 연결됩니다.",
                "遊戲的線上模式（EA Nation）會連線到這個社群伺服器，而不是已關閉的 EA 伺服器。");
        x("\"%s\" no es un nombre de servidor válido.", "„%s“ ist kein gültiger Servername.", "« %s » n'est pas un nom de serveur valide.", "«%s» non è un nome di server valido.", "\"%s\" is geen geldige servernaam.", "\"%s\" är inte ett giltigt servernamn.", "\"%s\" er ikke et gyldigt servernavn.", "\"%s\" ei ole kelvollinen palvelimen nimi.", "\"%s\"은(는) 올바른 서버 이름이 아닙니다.", "「%s」不是有效的伺服器名稱。");
        x("Driver del sistema", "Systemtreiber", "Pilote système", "Driver di sistema", "Systeemdriver", "Systemets drivrutin", "Systemdriver", "Järjestelmän ajuri", "시스템 드라이버", "系統驅動程式");
        x("Importar ZIP", "ZIP importieren", "Importer un ZIP", "Importa ZIP", "ZIP importeren", "Importera ZIP", "Importér ZIP", "Tuo ZIP", "ZIP 가져오기", "匯入 ZIP");
        x("Eliminar seleccionado", "Auswahl löschen", "Supprimer la sélection", "Elimina selezionato", "Selectie verwijderen", "Ta bort valda", "Slet valgte", "Poista valittu", "선택 항목 삭제", "刪除所選項目");
        x("No se pudo usar el driver: %s", "Der Treiber konnte nicht verwendet werden: %s", "Impossible d'utiliser le pilote : %s", "Impossibile usare il driver: %s", "De driver kon niet worden gebruikt: %s", "Drivrutinen kunde inte användas: %s", "Driveren kunne ikke bruges: %s", "Ajuria ei voitu käyttää: %s", "드라이버를 사용할 수 없습니다: %s", "無法使用驅動程式：%s");
        x("error al iniciar Vulkan.", "Vulkan konnte nicht gestartet werden.", "échec du démarrage de Vulkan.", "errore all'avvio di Vulkan.", "Vulkan kon niet starten.", "Vulkan kunde inte starta.", "Vulkan kunne ikke starte.", "Vulkanin käynnistys epäonnistui.", "Vulkan 시작 오류.", "Vulkan 啟動失敗。");
        x("Texturas BC: ", "BC-Texturen: ", "Textures BC : ", "Texture BC: ", "BC-textures: ", "BC-texturer: ", "BC-teksturer: ", "BC-tekstuurit: ", "BC 텍스처: ", "BC 材質：");
        x("en la GPU", "auf der GPU", "sur le GPU", "sulla GPU", "op de GPU", "på GPU:n", "på GPU'en", "GPU:lla", "GPU에서", "於 GPU");
        x("se convierten en la CPU", "werden auf der CPU umgewandelt", "converties sur le CPU", "convertite sulla CPU", "worden op de CPU omgezet", "konverteras på CPU:n", "konverteres på CPU'en", "muunnetaan CPU:lla", "CPU에서 변환", "於 CPU 轉換");
        x("Tipos de vértice sin soporte: ", "Nicht unterstützte Vertex-Typen: ", "Types de sommets non pris en charge : ", "Tipi di vertice non supportati: ", "Niet-ondersteunde vertextypen: ", "Vertextyper som inte stöds: ", "Vertextyper, der ikke understøttes: ", "Tukemattomat verteksityypit: ", "지원되지 않는 정점 형식: ", "不支援的頂點類型：");
        x("Compatible con el juego.", "Mit dem Spiel kompatibel.", "Compatible avec le jeu.", "Compatibile con il gioco.", "Compatibel met het spel.", "Kompatibel med spelet.", "Kompatibel med spillet.", "Yhteensopiva pelin kanssa.", "게임과 호환됩니다.", "與遊戲相容。");
        x("Faltan funciones: ", "Fehlende Funktionen: ", "Fonctions manquantes : ", "Funzioni mancanti: ", "Ontbrekende functies: ", "Funktioner saknas: ", "Manglende funktioner: ", "Puuttuvat ominaisuudet: ", "누락된 기능: ", "缺少功能：");
        x("Prueba del driver Vulkan", "Vulkan-Treibertest", "Test du pilote Vulkan", "Prova del driver Vulkan", "Vulkan-drivertest", "Test av Vulkan-drivrutin", "Test af Vulkan-driver", "Vulkan-ajurin testi", "Vulkan 드라이버 테스트", "Vulkan 驅動程式測試");
        x("Usar driver del sistema", "Systemtreiber verwenden", "Utiliser le pilote système", "Usa il driver di sistema", "Systeemdriver gebruiken", "Använd systemets drivrutin", "Brug systemdriver", "Käytä järjestelmän ajuria", "시스템 드라이버 사용", "使用系統驅動程式");
        x("Jugar igualmente", "Trotzdem spielen", "Jouer quand même", "Gioca comunque", "Toch spelen", "Spela ändå", "Spil alligevel", "Pelaa silti", "그래도 플레이", "仍要遊玩");
        x("Diagnóstico no válido: ", "Ungültige Diagnose: ", "Diagnostic invalide : ", "Diagnostica non valida: ", "Ongeldige diagnose: ", "Ogiltig diagnostik: ", "Ugyldig diagnostik: ", "Virheellinen diagnostiikka: ", "잘못된 진단: ", "無效的診斷：");
        x("La prueba se cerró o fue cancelada.", "Der Test wurde geschlossen oder abgebrochen.", "Le test s'est fermé ou a été annulé.", "La prova si è chiusa o è stata annullata.", "De test is gesloten of geannuleerd.", "Testet stängdes eller avbröts.", "Testen blev lukket eller annulleret.", "Testi suljettiin tai peruttiin.", "테스트가 종료되었거나 취소되었습니다.", "測試已關閉或取消。");
        x("Importando driver Vulkan…", "Vulkan-Treiber wird importiert…", "Importation du pilote Vulkan…", "Importazione del driver Vulkan…", "Vulkan-driver importeren…", "Importerar Vulkan-drivrutin…", "Importerer Vulkan-driver…", "Tuodaan Vulkan-ajuria…", "Vulkan 드라이버 가져오는 중…", "正在匯入 Vulkan 驅動程式…");
        x("Driver importado: %s. Usa Probar driver para comprobarlo.", "Treiber importiert: %s. Prüfe ihn mit Treiber testen.", "Pilote importé : %s. Utilise Tester le pilote pour le vérifier.", "Driver importato: %s. Usa Prova driver per verificarlo.", "Driver geïmporteerd: %s. Gebruik Driver testen om hem te controleren.", "Drivrutin importerad: %s. Använd Testa drivrutin för att kontrollera den.", "Driver importeret: %s. Brug Test driver for at kontrollere den.", "Ajuri tuotu: %s. Tarkista se kohdasta Testaa ajuri.", "드라이버를 가져왔습니다: %s. 드라이버 테스트로 확인하세요.", "已匯入驅動程式：%s。請用測試驅動程式檢查。");
        x("No se pudo importar el driver: ", "Der Treiber konnte nicht importiert werden: ", "Impossible d'importer le pilote : ", "Impossibile importare il driver: ", "De driver kon niet worden geïmporteerd: ", "Drivrutinen kunde inte importeras: ", "Driveren kunne ikke importeres: ", "Ajuria ei voitu tuoda: ", "드라이버를 가져올 수 없습니다: ", "無法匯入驅動程式：");
        x("El juego se cerró", "Das Spiel wurde beendet", "Le jeu s'est fermé", "Il gioco si è chiuso", "Het spel is afgesloten", "Spelet stängdes", "Spillet lukkede", "Peli sulkeutui", "게임이 종료되었습니다", "遊戲已關閉");
        x("Ahora no", "Jetzt nicht", "Pas maintenant", "Non ora", "Niet nu", "Inte nu", "Ikke nu", "Ei nyt", "나중에", "暫時不要");
        x("No hay un navegador para abrir %s", "Kein Browser zum Öffnen von %s vorhanden", "Aucun navigateur pour ouvrir %s", "Nessun browser per aprire %s", "Geen browser om %s te openen", "Ingen webbläsare kan öppna %s", "Ingen browser til at åbne %s", "Ei selainta osoitteen %s avaamiseen", "%s을(를) 열 브라우저가 없습니다", "沒有可開啟 %s 的瀏覽器");

        // Game options (GameOptions).
        x("Resolución interna", "Interne Auflösung", "Résolution interne", "Risoluzione interna", "Interne resolutie", "Intern upplösning", "Intern opløsning", "Sisäinen tarkkuus", "내부 해상도", "內部解析度");
        x("Nativa · máxima calidad", "Nativ · beste Qualität", "Native · qualité maximale", "Nativa · massima qualità", "Native · beste kwaliteit", "Inbyggd · bästa kvalitet", "Indbygget · bedste kvalitet", "Natiivi · paras laatu", "기본 · 최고 품질", "原生 · 最佳畫質");
        x("75% · equilibrada", "75 % · ausgewogen", "75 % · équilibrée", "75% · bilanciata", "75% · gebalanceerd", "75 % · balanserad", "75 % · balanceret", "75 % · tasapainoinen", "75% · 균형", "75% · 平衡");
        x("50% · máximo rendimiento", "50 % · beste Leistung", "50 % · performances maximales", "50% · massime prestazioni", "50% · beste prestaties", "50 % · bästa prestanda", "50 % · bedste ydeevne", "50 % · paras suorituskyky", "50% · 최고 성능", "50% · 最佳效能");
        x("720p · adaptada a la pantalla", "720p · an den Bildschirm angepasst", "720p · adaptée à l'écran", "720p · adattata allo schermo", "720p · aangepast aan het scherm", "720p · anpassad till skärmen", "720p · tilpasset skærmen", "720p · sovitettu näyttöön", "720p · 화면에 맞춤", "720p · 符合螢幕");
        x("480p · rendimiento", "480p · Leistung", "480p · performances", "480p · prestazioni", "480p · prestaties", "480p · prestanda", "480p · ydeevne", "480p · suorituskyky", "480p · 성능", "480p · 效能");
        x("360p · máximo rendimiento", "360p · beste Leistung", "360p · performances maximales", "360p · massime prestazioni", "360p · beste prestaties", "360p · bästa prestanda", "360p · bedste ydeevne", "360p · paras suorituskyky", "360p · 최고 성능", "360p · 最佳效能");
        x("Límite de FPS", "FPS-Begrenzung", "Limite de FPS", "Limite FPS", "FPS-limiet", "FPS-gräns", "FPS-grænse", "FPS-raja", "FPS 제한", "FPS 上限");
        x("30 FPS · ahorra batería", "30 FPS · spart Akku", "30 FPS · économise la batterie", "30 FPS · risparmia batteria", "30 FPS · bespaart batterij", "30 FPS · sparar batteri", "30 FPS · sparer batteri", "30 FPS · säästää akkua", "30 FPS · 배터리 절약", "30 FPS · 省電");
        x("Sin límite", "Unbegrenzt", "Illimité", "Nessun limite", "Onbeperkt", "Obegränsat", "Ubegrænset", "Rajoittamaton", "제한 없음", "無上限");
        x("Pantalla panorámica", "Breitbild", "Écran large", "Widescreen", "Breedbeeld", "Bredbild", "Widescreen", "Laajakuva", "와이드스크린", "寬螢幕");
        x("HUD proporcional", "Proportionales HUD", "HUD proportionnel", "HUD proporzionale", "Proportionele HUD", "Proportionell HUD", "Proportional HUD", "Suhteutettu HUD", "비율 유지 HUD", "等比例 HUD");
        x("HUD original estirado", "Originales gestrecktes HUD", "HUD d'origine étiré", "HUD originale allungato", "Origineel uitgerekte HUD", "Original utsträckt HUD", "Original strakt HUD", "Alkuperäinen venytetty HUD", "늘어난 원본 HUD", "原始拉伸 HUD");
        x("Minimapa", "Minikarte", "Mini-carte", "Minimappa", "Minikaart", "Minikarta", "Minikort", "Minikartta", "미니맵", "小地圖");
        x("Arriba a la izquierda", "Oben links", "En haut à gauche", "In alto a sinistra", "Linksboven", "Uppe till vänster", "Øverst til venstre", "Ylävasen", "왼쪽 위", "左上");
        x("Abajo a la izquierda (original)", "Unten links (original)", "En bas à gauche (d'origine)", "In basso a sinistra (originale)", "Linksonder (origineel)", "Nere till vänster (original)", "Nederst til venstre (original)", "Alavasen (alkuperäinen)", "왼쪽 아래 (원본)", "左下（原始）");
        x("Sincronía CPU/GPU", "CPU/GPU-Synchronisation", "Synchronisation CPU/GPU", "Sincronia CPU/GPU", "CPU/GPU-synchronisatie", "CPU/GPU-synkronisering", "CPU/GPU-synkronisering", "CPU/GPU-synkronointi", "CPU/GPU 동기화", "CPU/GPU 同步");
        x("Rendimiento · CPU y GPU en paralelo", "Leistung · CPU und GPU parallel", "Performances · CPU et GPU en parallèle", "Prestazioni · CPU e GPU in parallelo", "Prestaties · CPU en GPU parallel", "Prestanda · CPU och GPU parallellt", "Ydeevne · CPU og GPU parallelt", "Suorituskyky · CPU ja GPU rinnakkain", "성능 · CPU와 GPU 병렬", "效能 · CPU 與 GPU 並行");
        x("Baja latencia · menos FPS", "Geringe Latenz · weniger FPS", "Faible latence · moins de FPS", "Bassa latenza · meno FPS", "Lage latentie · minder FPS", "Låg latens · färre FPS", "Lav latens · færre FPS", "Pieni viive · vähemmän FPS", "낮은 지연 · 낮은 FPS", "低延遲 · 較低 FPS");
        x("Texturas comprimidas", "Komprimierte Texturen", "Textures compressées", "Texture compresse", "Gecomprimeerde textures", "Komprimerade texturer", "Komprimerede teksturer", "Pakatut tekstuurit", "압축 텍스처", "壓縮材質");
        x("Automático · GPU si las soporta", "Automatisch · GPU, falls unterstützt", "Automatique · GPU si pris en charge", "Automatico · GPU se supportate", "Automatisch · GPU indien ondersteund", "Automatiskt · GPU om det stöds", "Automatisk · GPU hvis understøttet", "Automaattinen · GPU, jos tuettu", "자동 · 지원 시 GPU", "自動 · 支援時用 GPU");
        x("Convertir en CPU · compatibilidad", "Auf der CPU umwandeln · Kompatibilität", "Convertir sur le CPU · compatibilité", "Converti sulla CPU · compatibilità", "Omzetten op CPU · compatibiliteit", "Konvertera på CPU · kompatibilitet", "Konvertér på CPU · kompatibilitet", "Muunna CPU:lla · yhteensopivuus", "CPU에서 변환 · 호환성", "於 CPU 轉換 · 相容性");
        x("Mando Bluetooth/USB", "Bluetooth-/USB-Controller", "Manette Bluetooth/USB", "Controller Bluetooth/USB", "Bluetooth-/USB-controller", "Bluetooth/USB-handkontroll", "Bluetooth/USB-controller", "Bluetooth/USB-ohjain", "블루투스/USB 컨트롤러", "藍牙/USB 控制器");
        x("Como teclado · compatible", "Als Tastatur · kompatibel", "Comme clavier · compatible", "Come tastiera · compatibile", "Als toetsenbord · compatibel", "Som tangentbord · kompatibel", "Som tastatur · kompatibel", "Näppäimistönä · yhteensopiva", "키보드로 · 호환", "作為鍵盤 · 相容");
        x("Joystick DirectInput · analógico, experimental", "DirectInput-Joystick · analog, experimentell", "Joystick DirectInput · analogique, expérimental", "Joystick DirectInput · analogico, sperimentale", "DirectInput-joystick · analoog, experimenteel", "DirectInput-joystick · analog, experimentell", "DirectInput-joystick · analog, eksperimentel", "DirectInput-ohjain · analoginen, kokeellinen", "DirectInput 조이스틱 · 아날로그, 실험적", "DirectInput 搖桿 · 類比，實驗性");

        // In-game dialogs and touch controls (GameActivity, RacingControlsView).
        x("Este dispositivo no dispone de acelerómetro", "Dieses Gerät hat keinen Beschleunigungssensor", "Cet appareil n'a pas d'accéléromètre", "Questo dispositivo non ha un accelerometro", "Dit apparaat heeft geen versnellingsmeter", "Den här enheten saknar accelerometer", "Denne enhed har intet accelerometer", "Tässä laitteessa ei ole kiihtyvyysanturia", "이 기기에는 가속도계가 없습니다", "此裝置沒有加速度感測器");
        x("Girar inclinando el celular", "Durch Neigen des Telefons lenken", "Tourner en inclinant le téléphone", "Sterza inclinando il telefono", "Sturen door de telefoon te kantelen", "Styr genom att luta telefonen", "Styr ved at vippe telefonen", "Ohjaa kallistamalla puhelinta", "휴대폰을 기울여 조향", "傾斜手機轉向");
        x("Invertir dirección", "Richtung umkehren", "Inverser la direction", "Inverti direzione", "Richting omkeren", "Invertera riktning", "Vend retning", "Käännä suunta", "방향 반전", "反轉方向");
        x("Sensibilidad: %s×", "Empfindlichkeit: %s×", "Sensibilité : %s×", "Sensibilità: %s×", "Gevoeligheid: %s×", "Känslighet: %s×", "Følsomhed: %s×", "Herkkyys: %s×", "감도: %s×", "靈敏度：%s×");
        x("Sostén el celular en tu posición de juego al aplicar. La inclinación activa izquierda/derecha; los pedales siguen siendo táctiles.",
                "Halte das Telefon beim Übernehmen in deiner Spielposition. Neigen lenkt nach links/rechts; die Pedale bleiben auf dem Touchscreen.",
                "Tiens le téléphone dans ta position de jeu en appliquant. L'inclinaison dirige à gauche/droite ; les pédales restent tactiles.",
                "Tieni il telefono nella tua posizione di gioco quando applichi. L'inclinazione sterza a sinistra/destra; i pedali restano sul touch screen.",
                "Houd de telefoon bij het toepassen in je speelhouding. Kantelen stuurt links/rechts; de pedalen blijven op het touchscreen.",
                "Håll telefonen i din spelställning när du tillämpar. Lutning styr vänster/höger; pedalerna stannar på pekskärmen.",
                "Hold telefonen i din spillestilling, når du anvender. Vipning styrer til venstre/højre; pedalerne forbliver på berøringsskærmen.",
                "Pidä puhelinta pelausasennossa, kun otat asetuksen käyttöön. Kallistus ohjaa vasemmalle/oikealle; polkimet pysyvät kosketusnäytöllä.",
                "적용할 때 휴대폰을 플레이 자세로 잡으세요. 기울이면 좌우로 조향되며, 페달은 터치로 유지됩니다.",
                "套用時請以遊玩姿勢拿著手機。傾斜控制左右轉向；踏板仍使用觸控。");
        x("Conducción por inclinación", "Neigungssteuerung", "Conduite par inclinaison", "Guida a inclinazione", "Kantelbesturing", "Lutningsstyrning", "Vippestyring", "Kallistusohjaus", "기울기 조향", "傾斜駕駛");
        x("Aplicar y calibrar", "Übernehmen und kalibrieren", "Appliquer et calibrer", "Applica e calibra", "Toepassen en kalibreren", "Tillämpa och kalibrera", "Anvend og kalibrér", "Ota käyttöön ja kalibroi", "적용 및 보정", "套用並校準");
        x("Nombre, correo o contraseña", "Name, E-Mail oder Passwort", "Nom, e-mail ou mot de passe", "Nome, e-mail o password", "Naam, e-mail of wachtwoord", "Namn, e-post eller lösenord", "Navn, e-mail eller adgangskode", "Nimi, sähköposti tai salasana", "이름, 이메일 또는 비밀번호", "名稱、電子郵件或密碼");
        x("Reemplazar el nombre actual", "Aktuellen Namen ersetzen", "Remplacer le nom actuel", "Sostituisci il nome attuale", "Huidige naam vervangen", "Ersätt nuvarande namn", "Erstat det nuværende navn", "Korvaa nykyinen nimi", "현재 이름 바꾸기", "取代目前名稱");
        x("Escribir en el juego", "Im Spiel schreiben", "Écrire dans le jeu", "Scrivi nel gioco", "Typen in het spel", "Skriv i spelet", "Skriv i spillet", "Kirjoita peliin", "게임에 입력", "在遊戲中輸入");
        x("Escribir", "Schreiben", "Écrire", "Scrivi", "Typen", "Skriv", "Skriv", "Kirjoita", "입력", "輸入");
        x("Hasta 40 caracteres: letras sin tildes, números y . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Bis zu 40 Zeichen: Buchstaben ohne Umlaute und Akzente, Ziffern und . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Jusqu'à 40 caractères : lettres sans accents, chiffres et . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Fino a 40 caratteri: lettere senza accenti, numeri e . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Tot 40 tekens: letters zonder accenten, cijfers en . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Upp till 40 tecken: bokstäver utan å, ä, ö och accenter, siffror och . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Op til 40 tegn: bogstaver uden æ, ø, å og accenter, tal og . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "Enintään 40 merkkiä: kirjaimet ilman ä-, ö- ja å-kirjaimia, numerot ja . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "최대 40자: 악센트 없는 영문자, 숫자 및 . , - _ @ + ! # $ % & * ( ) = ? / ; :",
                "最多 40 個字元：不含重音的英文字母、數字及 . , - _ @ + ! # $ % & * ( ) = ? / ; :");
        x("Permite acceso a archivos para leer la carpeta nfsmw de la memoria interna", "Erlaube den Dateizugriff, um den Ordner nfsmw im internen Speicher zu lesen", "Autorise l'accès aux fichiers pour lire le dossier nfsmw du stockage interne", "Consenti l'accesso ai file per leggere la cartella nfsmw della memoria interna", "Sta bestandstoegang toe om de map nfsmw in de interne opslag te lezen", "Tillåt filåtkomst för att läsa mappen nfsmw i intern lagring", "Tillad filadgang for at læse mappen nfsmw i intern lagerplads", "Salli tiedostojen käyttö, jotta sisäisen tallennustilan nfsmw-kansio voidaan lukea", "내부 저장소의 nfsmw 폴더를 읽을 수 있도록 파일 접근을 허용하세요", "請允許檔案存取，以讀取內部儲存空間中的 nfsmw 資料夾");
        x("Controles del juego", "Spielsteuerung", "Commandes du jeu", "Controlli di gioco", "Spelbesturing", "Spelkontroller", "Spilstyring", "Pelin ohjaimet", "게임 조작", "遊戲控制");
        x("RESTABLECER", "ZURÜCKSETZEN", "RÉINITIALISER", "RIPRISTINA", "HERSTELLEN", "ÅTERSTÄLL", "NULSTIL", "PALAUTA", "초기화", "重設");
        x("GUARDAR", "SPEICHERN", "ENREGISTRER", "SALVA", "OPSLAAN", "SPARA", "GEM", "TALLENNA", "저장", "儲存");
        x("CANCELAR", "ABBRECHEN", "ANNULER", "ANNULLA", "ANNULEREN", "AVBRYT", "ANNULLER", "PERUUTA", "취소", "取消");
        x("Opciones de controles", "Steuerungsoptionen", "Options des commandes", "Opzioni dei controlli", "Besturingsopties", "Kontrollalternativ", "Styringsindstillinger", "Ohjainasetukset", "조작 옵션", "控制選項");
        x("Estilo: clásico / Xbox / PlayStation", "Stil: klassisch / Xbox / PlayStation", "Style : classique / Xbox / PlayStation", "Stile: classico / Xbox / PlayStation", "Stijl: klassiek / Xbox / PlayStation", "Stil: klassisk / Xbox / PlayStation", "Stil: klassisk / Xbox / PlayStation", "Tyyli: klassinen / Xbox / PlayStation", "스타일: 클래식 / Xbox / PlayStation", "樣式：經典 / Xbox / PlayStation");
        x("Guardar layout con nombre", "Layout unter Namen speichern", "Enregistrer la disposition sous un nom", "Salva layout con nome", "Indeling opslaan met naam", "Spara layout med namn", "Gem layout med navn", "Tallenna asettelu nimellä", "이름을 지정해 레이아웃 저장", "以名稱儲存配置");
        x("Cargar layout personalizado", "Eigenes Layout laden", "Charger une disposition perso", "Carica layout personalizzato", "Eigen indeling laden", "Läs in egen layout", "Indlæs eget layout", "Lataa oma asettelu", "사용자 레이아웃 불러오기", "載入自訂配置");
        x("Estilo de conducción", "Fahrstil", "Style de conduite", "Stile di guida", "Rijstijl", "Körstil", "Kørestil", "Ajotyyli", "주행 스타일", "駕駛樣式");
        x("Clásico · flechas y pedales", "Klassisch · Pfeile und Pedale", "Classique · flèches et pédales", "Classico · frecce e pedali", "Klassiek · pijlen en pedalen", "Klassisk · pilar och pedaler", "Klassisk · pile og pedaler", "Klassinen · nuolet ja polkimet", "클래식 · 화살표와 페달", "經典 · 方向鍵與踏板");
        x("Xbox · volante y A / B / X / Y", "Xbox · Lenkrad und A / B / X / Y", "Xbox · volant et A / B / X / Y", "Xbox · volante e A / B / X / Y", "Xbox · stuur en A / B / X / Y", "Xbox · ratt och A / B / X / Y", "Xbox · rat og A / B / X / Y", "Xbox · ratti ja A / B / X / Y", "Xbox · 핸들과 A / B / X / Y", "Xbox · 方向盤與 A / B / X / Y");
        x("PlayStation · volante y × / ○ / □ / △", "PlayStation · Lenkrad und × / ○ / □ / △", "PlayStation · volant et × / ○ / □ / △", "PlayStation · volante e × / ○ / □ / △", "PlayStation · stuur en × / ○ / □ / △", "PlayStation · ratt och × / ○ / □ / △", "PlayStation · rat og × / ○ / □ / △", "PlayStation · ratti ja × / ○ / □ / △", "PlayStation · 핸들과 × / ○ / □ / △", "PlayStation · 方向盤與 × / ○ / □ / △");
        x("Nombre del layout", "Name des Layouts", "Nom de la disposition", "Nome del layout", "Naam van de indeling", "Layoutens namn", "Layoutets navn", "Asettelun nimi", "레이아웃 이름", "配置名稱");
        x("Guardar diseño de conducción", "Fahr-Layout speichern", "Enregistrer la disposition de conduite", "Salva layout di guida", "Rij-indeling opslaan", "Spara körlayout", "Gem kørelayout", "Tallenna ajoasettelu", "주행 레이아웃 저장", "儲存駕駛配置");
        x("Guardar diseño de menú", "Menü-Layout speichern", "Enregistrer la disposition du menu", "Salva layout del menu", "Menu-indeling opslaan", "Spara menylayout", "Gem menulayout", "Tallenna valikkoasettelu", "메뉴 레이아웃 저장", "儲存選單配置");
        x("Escribe un nombre", "Gib einen Namen ein", "Saisis un nom", "Inserisci un nome", "Voer een naam in", "Ange ett namn", "Indtast et navn", "Kirjoita nimi", "이름을 입력하세요", "輸入名稱");
        x("Layout guardado: %s", "Layout gespeichert: %s", "Disposition enregistrée : %s", "Layout salvato: %s", "Indeling opgeslagen: %s", "Layout sparad: %s", "Layout gemt: %s", "Asettelu tallennettu: %s", "레이아웃 저장됨: %s", "已儲存配置：%s");
        x("No se pudo guardar el layout", "Das Layout konnte nicht gespeichert werden", "Impossible d'enregistrer la disposition", "Impossibile salvare il layout", "De indeling kon niet worden opgeslagen", "Layouten kunde inte sparas", "Layoutet kunne ikke gemmes", "Asettelua ei voitu tallentaa", "레이아웃을 저장할 수 없습니다", "無法儲存配置");
        x("Todavía no hay layouts guardados para este modo", "Für diesen Modus sind noch keine Layouts gespeichert", "Aucune disposition enregistrée pour ce mode", "Non ci sono ancora layout salvati per questa modalità", "Nog geen indelingen opgeslagen voor deze modus", "Inga layouter sparade för detta läge än", "Ingen gemte layouts til denne tilstand endnu", "Tälle tilalle ei ole vielä tallennettuja asetteluja", "이 모드에 저장된 레이아웃이 아직 없습니다", "此模式尚無已儲存的配置");
        x("Cargar layout", "Layout laden", "Charger une disposition", "Carica layout", "Indeling laden", "Läs in layout", "Indlæs layout", "Lataa asettelu", "레이아웃 불러오기", "載入配置");
        x("No se pudo cargar el layout", "Das Layout konnte nicht geladen werden", "Impossible de charger la disposition", "Impossibile caricare il layout", "De indeling kon niet worden geladen", "Layouten kunde inte läsas in", "Layoutet kunne ikke indlæses", "Asettelua ei voitu ladata", "레이아웃을 불러올 수 없습니다", "無法載入配置");
        x("Sí", "Ja", "Oui", "Sì", "Ja", "Ja", "Ja", "Kyllä", "예", "是");
        x("No", "Nein", "Non", "No", "Nee", "Nej", "Nej", "Ei", "아니요", "否");
        x("Atrás", "Zurück", "Retour", "Indietro", "Terug", "Tillbaka", "Tilbage", "Takaisin", "뒤로", "返回");
        x("Clásico", "Klassisch", "Classique", "Classico", "Klassiek", "Klassisk", "Klassisk", "Klassinen", "클래식", "經典");
        x("Sensibilidad", "Empfindlichkeit", "Sensibilité", "Sensibilità", "Gevoeligheid", "Känslighet", "Følsomhed", "Herkkyys", "감도", "靈敏度");
        x("Controles", "Steuerung", "Commandes", "Controlli", "Besturing", "Kontroller", "Styring", "Ohjaimet", "조작", "控制");
        x("Editar controles", "Steuerung bearbeiten", "Modifier les commandes", "Modifica controlli", "Besturing bewerken", "Redigera kontroller", "Redigér styring", "Muokkaa ohjaimia", "조작 편집", "編輯控制");
        x("Tamaño", "Größe", "Taille", "Dimensione", "Grootte", "Storlek", "Størrelse", "Koko", "크기", "大小");
        x("Píxeles", "Pixel", "Pixels", "Pixel", "Pixels", "Pixlar", "Pixels", "Pikselit", "픽셀", "像素");
        x("Visible", "Sichtbar", "Visible", "Visibile", "Zichtbaar", "Synlig", "Synlig", "Näkyvä", "표시", "顯示");
        x("Predeterminado", "Standard", "Par défaut", "Predefinito", "Standaard", "Standard", "Standard", "Oletus", "기본값", "預設");
        x("Opciones", "Optionen", "Options", "Opzioni", "Opties", "Alternativ", "Indstillinger", "Asetukset", "옵션", "選項");
        x("Idioma", "Sprache", "Langue", "Lingua", "Taal", "Språk", "Sprog", "Kieli", "언어", "語言");
        x("Restablecer", "Zurücksetzen", "Réinitialiser", "Ripristina", "Herstellen", "Återställ", "Nulstil", "Palauta", "초기화", "重設");
        x("Mover la interfaz del juego", "Spiel-HUD verschieben", "Déplacer l'interface du jeu", "Sposta l'interfaccia del gioco", "Spel-HUD verplaatsen", "Flytta spelets HUD", "Flyt spillets HUD", "Siirrä pelin HUD:ia", "게임 HUD 이동", "移動遊戲介面");
        x("Gatillos adaptativos", "Adaptive Trigger", "Gâchettes adaptatives", "Grilletti adattivi", "Adaptieve triggers", "Adaptiva avtryckare", "Adaptive triggere", "Mukautuvat liipaisimet", "적응형 트리거", "自適應扳機");
        x("Vibración de gatillos", "Trigger-Vibration", "Vibration des gâchettes", "Vibrazione dei grilletti", "Triggervibratie", "Avtryckarvibration", "Triggervibration", "Liipaisimien värinä", "트리거 진동", "扳機震動");
        x("Vibración de empuñaduras", "Griffvibration", "Vibration des poignées", "Vibrazione delle impugnature", "Handgreepvibratie", "Handtagsvibration", "Håndtagsvibration", "Kahvojen värinä", "그립 진동", "握把震動");
        x("Intensidad de vibración", "Vibrationsstärke", "Intensité des vibrations", "Intensità della vibrazione", "Trillingssterkte", "Vibrationsstyrka", "Vibrationsstyrke", "Värinän voimakkuus", "진동 세기", "震動強度");
        x("Mando + teléfono", "Controller + Telefon", "Manette + téléphone", "Controller + telefono", "Controller + telefoon", "Handkontroll + telefon", "Controller + telefon", "Ohjain + puhelin", "컨트롤러 + 휴대폰", "控制器 + 手機");
        x("Teléfono", "Telefon", "Téléphone", "Telefono", "Telefoon", "Telefon", "Telefon", "Puhelin", "휴대폰", "手機");
        x("Mando", "Controller", "Manette", "Controller", "Controller", "Handkontroll", "Controller", "Ohjain", "컨트롤러", "控制器");
        x("Automática", "Automatisch", "Automatique", "Automatica", "Automatisch", "Automatisk", "Automatisk", "Automaattinen", "자동", "自動");
        x("Desactivada", "Aus", "Désactivée", "Disattivata", "Uit", "Av", "Fra", "Pois", "끔", "關閉");
        x("Vibración", "Vibration", "Vibration", "Vibrazione", "Trillen", "Vibration", "Vibration", "Värinä", "진동", "震動");
        x("Restaurar valores predeterminados", "Standardwerte wiederherstellen", "Restaurer les valeurs par défaut", "Ripristina valori predefiniti", "Standaardwaarden herstellen", "Återställ standardvärden", "Gendan standardværdier", "Palauta oletusarvot", "기본값 복원", "還原預設值");
        x("Pulsa en el mando el botón para: %s", "Drücke am Controller die Taste für: %s", "Appuie sur le bouton de la manette pour : %s", "Premi sul controller il pulsante per: %s", "Druk op de controller op de knop voor: %s", "Tryck på handkontrollens knapp för: %s", "Tryk på controllerens knap til: %s", "Paina ohjaimen painiketta toiminnolle: %s", "다음 기능에 쓸 컨트롤러 버튼을 누르세요: %s", "請在控制器上按下用於此功能的按鈕：%s");
        x("Cruceta derecha", "Steuerkreuz rechts", "Croix directionnelle droite", "Croce direzionale destra", "D-pad rechts", "Styrkors höger", "D-pad højre", "Ristiohjain oikealle", "방향 패드 오른쪽", "十字鍵右");
        x("Cruceta izquierda", "Steuerkreuz links", "Croix directionnelle gauche", "Croce direzionale sinistra", "D-pad links", "Styrkors vänster", "D-pad venstre", "Ristiohjain vasemmalle", "방향 패드 왼쪽", "十字鍵左");
        x("Cruceta abajo", "Steuerkreuz unten", "Croix directionnelle bas", "Croce direzionale giù", "D-pad omlaag", "Styrkors ned", "D-pad ned", "Ristiohjain alas", "방향 패드 아래", "十字鍵下");
        x("Cruceta arriba", "Steuerkreuz oben", "Croix directionnelle haut", "Croce direzionale su", "D-pad omhoog", "Styrkors upp", "D-pad op", "Ristiohjain ylös", "방향 패드 위", "十字鍵上");
        x("Triángulo", "Dreieck", "Triangle", "Triangolo", "Driehoek", "Triangel", "Trekant", "Kolmio", "세모", "三角");
        x("Cuadrado", "Quadrat", "Carré", "Quadrato", "Vierkant", "Fyrkant", "Firkant", "Neliö", "네모", "方塊");
        x("Círculo", "Kreis", "Rond", "Cerchio", "Cirkel", "Cirkel", "Cirkel", "Ympyrä", "동그라미", "圓圈");
        x("Cruz", "Kreuz", "Croix", "Croce", "Kruis", "Kryss", "Kryds", "Risti", "엑스", "叉叉");
        x("Ninguno", "Keine", "Aucun", "Nessuno", "Geen", "Ingen", "Ingen", "Ei mitään", "없음", "無");
        x("Acción (carrera, tienda)", "Aktion (Rennen, Shop)", "Action (course, boutique)", "Azione (gara, negozio)", "Actie (race, winkel)", "Åtgärd (lopp, butik)", "Handling (løb, butik)", "Toiminto (kisa, kauppa)", "동작 (레이스, 상점)", "動作（比賽、商店）");
        x("Pausa", "Pause", "Pause", "Pausa", "Pauze", "Paus", "Pause", "Tauko", "일시정지", "暫停");
        x("Lista negra", "Blacklist", "Blacklist", "Blacklist", "Blacklist", "Svarta listan", "Sortlisten", "Musta lista", "블랙리스트", "黑名單");
        x("Speedbreaker", "Speedbreaker", "Speedbreaker", "Speedbreaker", "Speedbreaker", "Speedbreaker", "Speedbreaker", "Speedbreaker", "스피드브레이커", "Speedbreaker");
        x("Leer SMS", "SMS lesen", "Lire les SMS", "Leggi SMS", "Sms lezen", "Läs sms", "Læs sms", "Lue tekstiviesti", "SMS 읽기", "閱讀簡訊");
        x("Mapa del mundo", "Weltkarte", "Carte du monde", "Mappa del mondo", "Wereldkaart", "Världskarta", "Verdenskort", "Maailmankartta", "월드 맵", "世界地圖");
        x("Mirar atrás", "Zurückschauen", "Regarder derrière", "Guarda indietro", "Achterom kijken", "Titta bakåt", "Kig bagud", "Katso taakse", "뒤 보기", "向後看");
        x("Nitro", "Nitro", "Nitro", "Nitro", "Nitro", "Nitro", "Nitro", "Nitro", "니트로", "氮氣");
        x("Subir marcha", "Hochschalten", "Monter un rapport", "Marcia su", "Opschakelen", "Växla upp", "Skift op", "Vaihda ylös", "기어 올림", "升檔");
        x("Reducir marcha", "Herunterschalten", "Descendre un rapport", "Marcia giù", "Terugschakelen", "Växla ned", "Skift ned", "Vaihda alas", "기어 내림", "降檔");
        x("Cambiar cámara", "Kamera wechseln", "Changer de caméra", "Cambia telecamera", "Camera wisselen", "Byt kamera", "Skift kamera", "Vaihda kameraa", "카메라 변경", "切換視角");
        x("Freno de mano", "Handbremse", "Frein à main", "Freno a mano", "Handrem", "Handbroms", "Håndbremse", "Käsijarru", "핸드브레이크", "手煞車");
        x("Freno / marcha atrás", "Bremse / Rückwärts", "Frein / marche arrière", "Freno / retromarcia", "Rem / achteruit", "Broms / back", "Bremse / bakgear", "Jarru / peruutus", "브레이크 / 후진", "煞車 / 倒車");
        x("Acelerar", "Gas", "Accélérer", "Accelera", "Gas", "Gas", "Speeder", "Kaasu", "가속", "油門");
        x("Botones del mando", "Controllertasten", "Boutons de la manette", "Pulsanti del controller", "Controllerknoppen", "Handkontrollens knappar", "Controllerknapper", "Ohjaimen painikkeet", "컨트롤러 버튼", "控制器按鈕");
        x("Escala de flujo", "Flussskalierung", "Échelle du flux", "Scala del flusso", "Flowschaal", "Flödesskala", "Flowskala", "Virtauksen skaala", "흐름 배율", "光流比例");
        x("Modo rendimiento", "Leistungsmodus", "Mode performances", "Modalità prestazioni", "Prestatiemodus", "Prestandaläge", "Ydelsestilstand", "Suorituskykytila", "성능 모드", "效能模式");
        x("Falta Lossless.dll", "Keine Lossless.dll", "Lossless.dll manquant", "Manca Lossless.dll", "Geen Lossless.dll", "Lossless.dll saknas", "Lossless.dll mangler", "Lossless.dll puuttuu", "Lossless.dll 없음", "缺少 Lossless.dll");
        x("Generación de fotogramas", "Bildgenerierung", "Génération d'images", "Generazione di fotogrammi", "Framegeneratie", "Bildrutegenerering", "Billedgenerering", "Ruutujen generointi", "프레임 생성", "畫格生成");
        x("Abajo a la derecha", "Unten rechts", "En bas à droite", "In basso a destra", "Rechtsonder", "Nere till höger", "Nederst til højre", "Alaoikea", "오른쪽 아래", "右下");
        x("Abajo a la izquierda", "Unten links", "En bas à gauche", "In basso a sinistra", "Linksonder", "Nere till vänster", "Nederst til venstre", "Alavasen", "왼쪽 아래", "左下");
        x("Arriba a la derecha", "Oben rechts", "En haut à droite", "In alto a destra", "Rechtsboven", "Uppe till höger", "Øverst til højre", "Yläoikea", "오른쪽 위", "右上");
        x("Esquina de la telemetría", "Telemetrie-Ecke", "Coin de la télémétrie", "Angolo della telemetria", "Hoek van telemetrie", "Telemetrins hörn", "Telemetriens hjørne", "Telemetrian kulma", "텔레메트리 위치", "遙測位置");
        x("En una línea", "Eine Zeile", "Sur une ligne", "Su una riga", "Eén regel", "En rad", "Én linje", "Yhdellä rivillä", "한 줄", "單行");
        x("Apilada", "Gestapelt", "Empilée", "Impilata", "Gestapeld", "Staplad", "Stablet", "Pinottu", "세로 배치", "堆疊");
        x("Disposición de la telemetría", "Telemetrie-Anordnung", "Disposition de la télémétrie", "Disposizione della telemetria", "Indeling van telemetrie", "Telemetrins layout", "Telemetriens layout", "Telemetrian asettelu", "텔레메트리 배치", "遙測配置");
        x("Completa", "Vollständig", "Complète", "Completa", "Volledig", "Fullständig", "Fuld", "Täysi", "전체", "完整");
        x("Temperaturas", "Temperaturen", "Températures", "Temperature", "Temperaturen", "Temperaturer", "Temperaturer", "Lämpötilat", "온도", "溫度");
        x("Telemetría", "Telemetrie", "Télémétrie", "Telemetria", "Telemetrie", "Telemetri", "Telemetri", "Telemetria", "텔레메트리", "遙測");
        x("Apagado", "Aus", "Désactivé", "Spento", "Uit", "Av", "Fra", "Pois", "끔", "關閉");
        x("Automático", "Automatisch", "Automatique", "Automatico", "Automatisch", "Automatiskt", "Automatisk", "Automaattinen", "자동", "自動");
        x("Turbo de GPU", "GPU-Turbo", "Turbo GPU", "Turbo GPU", "GPU-turbo", "GPU-turbo", "GPU-turbo", "GPU-turbo", "GPU 터보", "GPU 加速");
    }
}
