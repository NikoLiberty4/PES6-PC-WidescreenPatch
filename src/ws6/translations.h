/* Every text the patch adds to the game's menus, in the six languages of PES 6.
 *
 * THIS FILE IS UTF-8 (ws6.c is not): accents are typed as they are.
 *
 * To change a text:   edit it here, build, done.
 * To add a text:      copy a TXT block, give it a new name, and use tx(T_NAME) in ws6.c.
 * To leave one out:   delete its line; the English text is shown instead.
 *
 *   EN English   FR French   DE German   IT Italian   ES Spanish   PL Polish
 *
 * Labels: about 30 letters fit. Values: about 16. Help lines: any length (the bar scrolls), but short ones read better.
 * The ini file always keeps its English words (PresentationStyle = Modern ...): they do not come from here.
 * Preview a language without changing the game's: [Debug] Language = FR in widescreen6.ini (then reopen the page).
 *
 * Words the game has itself (On / Off, Low / High, Brightness ...) follow the game's own translations. */

/* ---- Values shared by several rows ------------------------------------------------------------------- */
TXT(ON,            EN("On"), FR("On"), DE("An"), IT("On"), ES("On"), PL("Wł."))
TXT(OFF,           EN("Off"), FR("Off"), DE("Aus"), IT("Off"), ES("Off"), PL("Wył."))

/* button prompt at the bottom of Graphics Settings: every row back to its default (2026-12-31) */
TXT(DEFAULT,       EN("Default"), FR("Par défaut"), DE("Standard"), IT("Predefinito"), ES("Predeterminado"), PL("Domyślne"))

/* ---- Main menu > Options ------------------------------------------------------------------------------- */
TXT(GRAPHICS_SETTINGS,
    EN("Graphics Settings"),
    FR("Réglages graphiques"),
    DE("Grafik-Einstellungen"),
    IT("Impostazioni grafiche"),
    ES("Ajustes gráficos"),
    PL("Ustawienia grafiki"))
TXT(GRAPHICS_SETTINGS_HELP,
    EN("Adjust the display: resolution, window mode, rendering quality, VSync and colours."),
    FR("Réglez l'affichage : résolution, mode fenêtre, qualité du rendu, VSync et couleurs."),
    DE("Anzeige anpassen: Auflösung, Fenstermodus, Darstellungsqualität, VSync und Farben."),
    IT("Regola lo schermo: risoluzione, modalità finestra, qualità grafica, VSync e colori."),
    ES("Ajusta la imagen: resolución, modo de ventana, calidad gráfica, VSync y colores."),
    PL("Dostosuj obraz: rozdzielczość, tryb okna, jakość grafiki, VSync i kolory."))

/* ---- Graphics Settings, page 1: rows -------------------------------------------------------------------- */
TXT(RESOLUTION,
    EN("Resolution"), FR("Résolution"), DE("Auflösung"), IT("Risoluzione"), ES("Resolución"), PL("Rozdzielczość"))
TXT(RESOLUTION_SCALE,
    EN("Resolution Scale"),
    FR("Échelle de résolution"),
    DE("Auflösungsskalierung"),
    IT("Scala risoluzione"),
    ES("Escala de resolución"),
    PL("Skala rozdzielczości"))
TXT(WINDOW_MODE,
    EN("Window Mode"), FR("Mode fenêtre"), DE("Fenstermodus"), IT("Modalità finestra"), ES("Modo de ventana"), PL("Tryb okna"))
TXT(GAMEPLAY_UI_SCALE,
    EN("Gameplay UI Scale"),
    FR("Taille de l'interface en match"),
    DE("Anzeigengröße im Spiel"),
    IT("Scala interfaccia in partita"),
    ES("Escala de interfaz en partido"),
    PL("Skala interfejsu w meczu"))
TXT(RENDERING_QUALITY,
    EN("Rendering Quality"),
    FR("Qualité du rendu"),
    DE("Darstellungsqualität"),
    IT("Qualità grafica"),
    ES("Calidad gráfica"),
    PL("Jakość grafiki"))
TXT(VSYNC,         EN("VSync"))
TXT(FRAME_LIMIT,
    EN("Frame Limit"),
    FR("Limite d'images/s"),
    DE("Bildratenlimit"),
    IT("Limite fotogrammi"),
    ES("Límite de fotogramas"),
    PL("Limit klatek"))
TXT(ANISOTROPIC,
    EN("Anisotropic Filtering"),
    FR("Filtrage anisotrope"),
    DE("Anisotrope Filterung"),
    IT("Filtro anisotropico"),
    ES("Filtrado anisotrópico"),
    PL("Filtrowanie anizotropowe"))
TXT(HIGH_RES_ASSETS,
    EN("High Resolution Menu Assets"),
    FR("Textures des menus en HD"),
    DE("Hochauflösende Menügrafiken"),
    IT("Grafica dei menu in HD"),
    ES("Gráficos de menú en HD"),
    PL("Grafika menu w HD"))
TXT(SKIP_INTRO,
    EN("Skip Intro"), FR("Passer l'introduction"), DE("Intro überspringen"), IT("Salta introduzione"), ES("Saltar introducción"), PL("Pomiń wprowadzenie"))
TXT(SKIP_DEMO,
    EN("Skip Gameplay Demo"), FR("Passer la démo de jeu"), DE("Spieldemo überspringen"), IT("Salta demo di gioco"), ES("Saltar demo de juego"), PL("Pomiń demo rozgrywki"))

/* ---- Graphics Settings, page 1: values ------------------------------------------------------------------ */
TXT(WINDOWED,      EN("Windowed"), FR("Fenêtré"), DE("Fenster"), IT("Finestra"), ES("Ventana"), PL("Okno"))
TXT(BORDERLESS,    EN("Borderless"), FR("Sans bordure"), DE("Randlos"), IT("Senza bordi"), ES("Sin bordes"), PL("Bez ramek"))
TXT(FULLSCREEN,    EN("Fullscreen"), FR("Plein écran"), DE("Vollbild"), IT("Schermo intero"), ES("Pantalla completa"), PL("Pełny ekran"))
TXT(QUALITY_LOW,   EN("Low"), FR("Basse"), DE("Niedrig"), IT("Bassa"), ES("Baja"), PL("Niska"))
TXT(QUALITY_MEDIUM, EN("Medium"), FR("Moyenne"), DE("Mittel"), IT("Media"), ES("Media"), PL("Średnia"))
TXT(QUALITY_HIGH,  EN("High"), FR("Élevée"), DE("Hoch"), IT("Alta"), ES("Alta"), PL("Wysoka"))
TXT(QUALITY_MAX,   EN("Max"), FR("Maxi."), DE("Max."), IT("Massima"), ES("Máx."), PL("Maks."))
TXT(UNLIMITED,     EN("Unlimited"), FR("Illimitée"), DE("Unbegrenzt"), IT("Illimitato"), ES("Sin límite"), PL("Bez limitu"))

/* ---- Picture settings (page 2 of Graphics Settings and of the match's Screen Settings) ------------------ */
TXT(PICTURE,       EN("Picture"), FR("Image"), DE("Bild"), IT("Immagine"), ES("Imagen"), PL("Obraz"))
TXT(BRIGHTNESS,    EN("Brightness"), FR("Luminosité"), DE("Helligkeit"), IT("Luminosità"), ES("Brillo"), PL("Jasność"))
TXT(CONTRAST,      EN("Contrast"), FR("Contraste"), DE("Kontrast"), IT("Contrasto"), ES("Contraste"), PL("Kontrast"))
TXT(SATURATION,    EN("Saturation"), FR("Saturation"), DE("Sättigung"), IT("Saturazione"), ES("Saturación"), PL("Nasycenie"))
TXT(HUE,           EN("Hue"), FR("Teinte"), DE("Farbton"), IT("Tonalità"), ES("Tono"), PL("Odcień"))
TXT(CRT_MODE,      EN("CRT Mode"), FR("Mode CRT"), DE("Röhren-TV-Modus"), IT("Modalità CRT"), ES("Modo CRT"), PL("Tryb CRT"))
TXT(CRT_FLAT,      EN("Flat"), FR("Plat"), DE("Flach"), IT("Piatto"), ES("Plano"), PL("Płaski"))
TXT(CRT_CURVED,    EN("Curved"), FR("Incurvé"), DE("Gewölbt"), IT("Curvo"), ES("Curvo"), PL("Zakrzywiony"))
TXT(COLOUR_VISION,
    EN("Colour Blindness Mode"),
    FR("Mode daltonien"),
    DE("Farbenblind-Modus"),
    IT("Modalità daltonici"),
    ES("Modo para daltónicos"),
    PL("Tryb dla daltonistów"))
TXT(DEUTERANOPIA,  EN("Deuteranopia"), FR("Deutéranopie"), DE("Deuteranopie"), IT("Deuteranopia"), ES("Deuteranopía"), PL("Deuteranopia"))
TXT(TRITANOPIA,    EN("Tritanopia"), FR("Tritanopie"), DE("Tritanopie"), IT("Tritanopia"), ES("Tritanopía"), PL("Tritanopia"))
TXT(ACHROMATOPSIA, EN("Achromatopsia"), FR("Achromatopsie"), DE("Achromatopsie"), IT("Acromatopsia"), ES("Acromatopsia"), PL("Achromatopsja"))
TXT(BOLD_TEXT,     EN("Bold Text"), FR("Texte en gras"), DE("Fetter Text"), IT("Testo in grassetto"), ES("Texto en negrita"), PL("Pogrubiony tekst"))

/* first row of page 2 of Graphics Settings and Screen Settings (2026-12-27) */
TXT(HUD_STYLE,
    EN("Presentation Style"),
    FR("Style de présentation"),
    DE("Präsentationsstil"),
    IT("Stile di presentazione"),
    ES("Estilo de presentación"),
    PL("Styl prezentacji"))
TXT(STYLE_CLASSIC, EN("Classic"), FR("Classique"), DE("Klassisch"), IT("Classico"), ES("Clásico"), PL("Klasyczny"))
TXT(STYLE_MODERN,  EN("Modern"), FR("Moderne"), DE("Modern"), IT("Moderno"), ES("Moderno"), PL("Nowoczesny"))

/* ---- Match: Screen Settings, page 1 --------------------------------------------------------------------- */
TXT(CPU_PLAYER_NAME,
    EN("CPU Player Name"),
    FR("Nom du joueur COM"),
    DE("Spielername (COM)"),
    IT("Nome giocatore COM"),
    ES("Nombre del jugador COM"),
    PL("Nazwisko gracza KOM"))
TXT(BALL_MARKER,
    EN("Ball Marker"), FR("Repère du ballon"), DE("Ballmarkierung"), IT("Indicatore pallone"), ES("Marca del balón"), PL("Znacznik piłki"))
TXT(COMPETITION_LOGO,
    EN("Competition Logo"),
    FR("Logo de la compétition"),
    DE("Wettbewerbslogo"),
    IT("Logo competizione"),
    ES("Logo de la competición"),
    PL("Logo rozgrywek"))
/* Stamina Gauge */
TXT(ON_PLAYER_ONLY, EN("On - Player Only"), FR("On - Joueur seul"), DE("An - Nur Spieler"), IT("On - Solo giocatore"), ES("On - Solo jugador"), PL("Wł. - tylko gracz"))
TXT(ON_BOTH,       EN("On - Player and CPU"), FR("On - Les deux"), DE("An - Beide"), IT("On - Entrambi"), ES("On - Ambos"), PL("Wł. - obaj"))

/* ---- Match: Camera Type --------------------------------------------------------------------------------- */
TXT(CAMERA_ZOOM,   EN("Camera Zoom"), FR("Zoom de caméra"), DE("Kamerazoom"), IT("Zoom telecamera"), ES("Zoom de la cámara"), PL("Przybliżenie kamery"))
TXT(CAMERA_HEIGHT, EN("Camera Height"), FR("Hauteur de caméra"), DE("Kamerahöhe"), IT("Altezza telecamera"), ES("Altura de la cámara"), PL("Wysokość kamery"))

/* ---- Player Settings > Cursor Display: 7 bytes at most, an accented letter counts as 2 -------------------- */
TXT(CURSOR_EMPTY,  EN("Empty"), FR("Vide"), DE("Leer"), IT("Vuoto"), ES("Vacío"), PL("Puste"))

/* ---- Help lines of Graphics Settings --------------------------------------------------------------------- */
TXT(HELP_RESOLUTION_SCALE,
    EN("Size of the picture the game renders: above 100% is sharper, below 100% is faster."),
    FR("Taille de l'image calculée : plus de 100% est plus net, moins de 100% est plus rapide."),
    DE("Größe des berechneten Bildes: über 100% ist schärfer, unter 100% ist schneller."),
    IT("Dimensione dell'immagine elaborata: sopra il 100% è più nitida, sotto è più veloce."),
    ES("Tamaño de la imagen que genera el juego: más de 100% es más nítida, menos es más rápida."),
    PL("Rozmiar generowanego obrazu: powyżej 100% ostrzejszy, poniżej 100% szybszy."))
TXT(HELP_WINDOW_MODE,
    EN("Windowed, borderless full screen (covers the monitor) or exclusive full screen."),
    FR("Fenêtré, plein écran sans bordure (couvre le moniteur) ou plein écran exclusif."),
    DE("Fenster, randloses Vollbild (füllt den Monitor) oder exklusives Vollbild."),
    IT("Finestra, schermo intero senza bordi (copre il monitor) o schermo intero esclusivo."),
    ES("Ventana, pantalla completa sin bordes (cubre el monitor) o pantalla completa exclusiva."),
    PL("Okno, pełny ekran bez ramek (zajmuje cały monitor) lub wyłączny pełny ekran."))
TXT(HELP_GAMEPLAY_UI_SCALE,
    EN("Size of the match HUD and the pause menu during a match."),
    FR("Taille des affichages et du menu de pause pendant un match."),
    DE("Größe der Anzeigen und des Pausenmenüs während eines Spiels."),
    IT("Dimensione degli indicatori e del menu di pausa durante la partita."),
    ES("Tamaño de los indicadores y del menú de pausa durante el partido."),
    PL("Rozmiar wskaźników i menu pauzy podczas meczu."))
TXT(HELP_RENDERING_QUALITY,
    EN("Level of detail. Max: players always use their most detailed model and every camera shows the 3D crowd."),
    FR("Niveau de détail. Maxi. : joueurs toujours au modèle le plus détaillé et public en 3D avec toutes les caméras."),
    DE("Detailgrad. Max.: Spieler immer mit dem detailliertesten Modell, 3D-Publikum in jeder Kamera."),
    IT("Livello di dettaglio. Massima: giocatori sempre con il modello più dettagliato e pubblico 3D in ogni telecamera."),
    ES("Nivel de detalle. Máx.: jugadores siempre con el modelo más detallado y público en 3D en todas las cámaras."),
    PL("Poziom szczegółów. Maks.: zawsze najdokładniejsze modele piłkarzy i publiczność 3D w każdej kamerze."))
TXT(HELP_RESOLUTION,
    EN("Game resolution. Locked in Borderless mode, which uses the monitor's resolution."),
    FR("Résolution du jeu. Verrouillée en mode Sans bordure, qui utilise celle du moniteur."),
    DE("Auflösung des Spiels. Im Modus Randlos gesperrt: dort gilt die des Monitors."),
    IT("Risoluzione del gioco. Bloccata in modalità Senza bordi, che usa quella del monitor."),
    ES("Resolución del juego. Bloqueada en el modo Sin bordes, que usa la del monitor."),
    PL("Rozdzielczość gry. Zablokowana w trybie Bez ramek, który używa rozdzielczości monitora."))
TXT(HELP_VSYNC,
    EN("Vertical sync: even frame pacing and no tearing."),
    FR("Synchronisation verticale : images régulières et sans déchirure."),
    DE("Vertikale Synchronisation: gleichmäßige Bilder ohne Zerreißen."),
    IT("Sincronizzazione verticale: immagini regolari e senza sfasature."),
    ES("Sincronización vertical: imagen fluida y sin cortes."),
    PL("Synchronizacja pionowa: równe tempo klatek bez rozrywania obrazu."))
TXT(HELP_BRIGHTNESS,
    EN("Picture brightness: 10 is normal, lower is darker, higher is brighter."),
    FR("Luminosité de l'image : 10 est normal, moins est plus sombre, plus est plus clair."),
    DE("Bildhelligkeit: 10 ist normal, weniger ist dunkler, mehr ist heller."),
    IT("Luminosità dell'immagine: 10 è normale, meno è più scura, più è più chiara."),
    ES("Brillo de la imagen: 10 es normal, menos es más oscura, más es más clara."),
    PL("Jasność obrazu: 10 to wartość normalna, mniej to ciemniej, więcej to jaśniej."))
TXT(HELP_CRT_MODE,
    EN("Television look: scanlines and a fine colour mask. Flat: straight picture. Curved: bulges like a tube."),
    FR("Aspect téléviseur : lignes de balayage et trame de couleurs. Plat : image droite. Incurvé : bombé comme un tube."),
    DE("Fernseher-Optik: Bildzeilen und feine Farbmaske. Flach: gerades Bild. Gewölbt: wie eine Bildröhre."),
    IT("Aspetto da televisore: linee di scansione e trama di colori. Piatto: immagine dritta. Curvo: bombata come un tubo."),
    ES("Aspecto de televisor: líneas de barrido y trama de color. Plano: imagen recta. Curvo: abombada como un tubo."),
    PL("Wygląd telewizora: linie obrazu i drobna maska kolorów. Płaski: prosty obraz. Zakrzywiony: wypukły jak kineskop."))
TXT(HELP_CONTRAST,
    EN("Picture contrast: 10 is normal, lower is flatter, higher is stronger."),
    FR("Contraste de l'image : 10 est normal, moins est plus doux, plus est plus marqué."),
    DE("Bildkontrast: 10 ist normal, weniger ist flacher, mehr ist stärker."),
    IT("Contrasto dell'immagine: 10 è normale, meno è più tenue, più è più forte."),
    ES("Contraste de la imagen: 10 es normal, menos es más suave, más es más fuerte."),
    PL("Kontrast obrazu: 10 to wartość normalna, mniej to słabszy, więcej to mocniejszy."))
TXT(HELP_SATURATION,
    EN("Colour saturation: 10 is normal, lower is paler, higher is more colourful."),
    FR("Saturation des couleurs : 10 est normal, moins est plus pâle, plus est plus vif."),
    DE("Farbsättigung: 10 ist normal, weniger ist blasser, mehr ist kräftiger."),
    IT("Saturazione dei colori: 10 è normale, meno è più pallida, più è più vivace."),
    ES("Saturación del color: 10 es normal, menos es más pálido, más es más vivo."),
    PL("Nasycenie kolorów: 10 to wartość normalna, mniej to bledsze, więcej to żywsze."))
TXT(HELP_FRAME_LIMIT,
    EN("Highest frame rate. The game runs once per frame: above 60 the gameplay is faster, below 60 slower."),
    FR("Nombre maximal d'images par seconde. Au-dessus de 60 le jeu est plus rapide, en dessous plus lent."),
    DE("Höchste Bildrate. Das Spiel rechnet pro Bild: über 60 läuft es schneller, unter 60 langsamer."),
    IT("Numero massimo di fotogrammi. Sopra 60 il gioco è più veloce, sotto 60 è più lento."),
    ES("Máximo de fotogramas por segundo. Por encima de 60 el juego va más rápido, por debajo más lento."),
    PL("Maksymalna liczba klatek. Powyżej 60 gra działa szybciej, poniżej 60 wolniej."))
TXT(HELP_HUE,
    EN("Colour temperature: 0 is normal, below 0 is cooler (bluer), above 0 is warmer (redder)."),
    FR("Température des couleurs : 0 est normal, moins est plus froid (bleu), plus est plus chaud (rouge)."),
    DE("Farbtemperatur: 0 ist normal, unter 0 ist kühler (blauer), über 0 ist wärmer (röter)."),
    IT("Temperatura dei colori: 0 è normale, sotto 0 è più fredda (blu), sopra 0 è più calda (rossa)."),
    ES("Temperatura del color: 0 es normal, menos de 0 es más fría (azul), más de 0 es más cálida (roja)."),
    PL("Temperatura barw: 0 to wartość normalna, poniżej 0 chłodniej (niebiesko), powyżej 0 cieplej (czerwono)."))
TXT(HELP_HIGH_RES_ASSETS,
    EN("Redrawn high resolution menu textures, icons and the custom font. Off: the game's original look."),
    FR("Textures des menus et icônes redessinées en haute résolution et nouvelle police. Off : aspect original du jeu."),
    DE("Neu gezeichnete, hochauflösende Menütexturen, Symbole und eigene Schrift. Aus: Originaloptik des Spiels."),
    IT("Texture dei menu e icone ridisegnate in alta risoluzione e nuovo carattere. Off: aspetto originale del gioco."),
    ES("Texturas de los menús e iconos redibujados en alta resolución y nueva fuente. Off: aspecto original del juego."),
    PL("Tekstury menu i ikony narysowane na nowo w wysokiej rozdzielczości oraz własna czcionka. Wył.: oryginalny wygląd gry."))
TXT(HELP_SKIP_INTRO,
    EN("On: the game starts without the Konami, JFA and legal screens and the intro video."),
    FR("On : le jeu démarre sans les écrans Konami, JFA et mentions légales ni la vidéo d'introduction."),
    DE("An: Das Spiel startet ohne die Konami-, JFA- und Rechtshinweise und ohne das Intro-Video."),
    IT("On: il gioco si avvia senza le schermate Konami, JFA e note legali e senza il video introduttivo."),
    ES("On: el juego empieza sin las pantallas de Konami, JFA y avisos legales ni el vídeo de introducción."),
    PL("Wł.: gra uruchamia się bez ekranów Konami, JFA i informacji prawnych oraz bez filmu początkowego."))
TXT(HELP_SKIP_DEMO,
    EN("On: the start screen waits for a button instead of showing a demo match."),
    FR("On : l'écran titre attend une touche au lieu de lancer un match de démonstration."),
    DE("An: Der Startbildschirm wartet auf eine Taste, statt ein Demospiel zu zeigen."),
    IT("On: la schermata iniziale attende un tasto invece di mostrare una partita dimostrativa."),
    ES("On: la pantalla de inicio espera un botón en lugar de mostrar un partido de demostración."),
    PL("Wł.: ekran startowy czeka na przycisk zamiast pokazywać mecz demonstracyjny."))
TXT(HELP_ANISOTROPIC,
    EN("Sharper pitch and stands at a distance. Higher values look sharper but need more graphics power."),
    FR("Terrain et tribunes plus nets au loin. Une valeur élevée est plus nette mais demande plus de puissance graphique."),
    DE("Schärferes Spielfeld und Tribünen in der Ferne. Höhere Werte sind schärfer, brauchen aber mehr Grafikleistung."),
    IT("Campo e tribune più nitidi in lontananza. Valori più alti sono più nitidi ma richiedono più potenza grafica."),
    ES("Campo y gradas más nítidos a lo lejos. Los valores altos son más nítidos, pero exigen más potencia gráfica."),
    PL("Ostrzejsze boisko i trybuny w oddali. Wyższe wartości dają ostrzejszy obraz, ale wymagają mocniejszej grafiki."))
TXT(HELP_FPS_COUNTER,
    EN("Frame rate counter in the top left corner."),
    FR("Compteur d'images par seconde en haut à gauche."),
    DE("Bildratenanzeige in der oberen linken Ecke."),
    IT("Contatore dei fotogrammi in alto a sinistra."),
    ES("Contador de fotogramas en la esquina superior izquierda."),
    PL("Licznik klatek w lewym górnym rogu."))
TXT(HELP_BOLD_TEXT,
    EN("Menu and match texts in the bold cut of the custom font (High Resolution Menu Assets on)."),
    FR("Textes des menus et des matchs en gras (avec Textures des menus en HD activé)."),
    DE("Texte in Menüs und Spielen in fetter Schrift (wenn Hochauflösende Menügrafiken an ist)."),
    IT("Testi dei menu e delle partite in grassetto (con Grafica dei menu in HD attiva)."),
    ES("Textos de los menús y del partido en negrita (con Gráficos de menú en HD activado)."),
    PL("Teksty w menu i podczas meczu pogrubione (gdy Grafika menu w HD jest włączona)."))
TXT(HELP_HUD_STYLE,
    EN("Scoreboard and name bars: Classic (as in PES 6) or Modern (score beside the clock, team initials)."),
    FR("Score et barres de nom : Classique (comme dans PES 6) ou Moderne (score à côté du temps, initiales des équipes)."),
    DE("Spielstand und Namensleisten: Klassisch (wie in PES 6) oder Modern (Spielstand neben der Uhr, Teamkürzel)."),
    IT("Punteggio e barre dei nomi: Classico (come in PES 6) o Moderno (punteggio accanto al tempo, sigle delle squadre)."),
    ES("Marcador y barras de nombre: Clásico (como en PES 6) o Moderno (marcador junto al reloj, iniciales de los equipos)."),
    PL("Wynik i paski z nazwiskami: Klasyczny (jak w PES 6) lub Nowoczesny (wynik obok zegara, skróty drużyn)."))
TXT(HELP_COLOUR_VISION,
    EN("Easier to tell apart colours: Deuteranopia (red / green), Tritanopia (blue / yellow), Achromatopsia (greys)."),
    FR("Couleurs plus faciles à distinguer : deutéranopie (rouge / vert), tritanopie (bleu / jaune), achromatopsie (gris)."),
    DE("Farben leichter unterscheiden: Deuteranopie (Rot / Grün), Tritanopie (Blau / Gelb), Achromatopsie (Grautöne)."),
    IT("Colori più facili da distinguere: deuteranopia (rosso / verde), tritanopia (blu / giallo), acromatopsia (grigi)."),
    ES("Colores más fáciles de distinguir: deuteranopía (rojo / verde), tritanopía (azul / amarillo), acromatopsia (grises)."),
    PL("Kolory łatwiejsze do odróżnienia: deuteranopia (czerwony / zielony), tritanopia (niebieski / żółty), achromatopsja (szarości)."))
