#include "i18n.hpp"
#include "platform.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>
int g_lang = L_EN;
const char* const kLangNames[L_COUNT] = {"Français", "English", "Español", "Deutsch"};
static const char* const kCodes[L_COUNT] = {"fr", "en", "es", "de"};
static const char* const T[S_COUNT][L_COUNT] = {
    {"Jeux", "Games", "Juegos", "Spiele"},
    {"Mises à jour", "Updates", "Actualizaciones", "Updates"},
    {"DLC", "DLC", "DLC", "DLC"},
    {"Autres contenus Nintendo", "Other Nintendo content", "Otros contenidos de Nintendo", "Andere Nintendo-Inhalte"},
    {"Sauvegardes", "Save data", "Datos de guardado", "Speicherdaten"},
    {"Captures et vidéos", "Screenshots and videos", "Capturas y vídeos", "Screenshots und Videos"},
    {"Homebrew", "Homebrew", "Homebrew", "Homebrew"},
    {"Système et CFW", "System and CFW", "Sistema y CFW", "System und CFW"},
    {"Autres fichiers", "Other files", "Otros archivos", "Andere Dateien"},
    {"Non classé", "Unclassified", "Sin clasificar", "Nicht zugeordnet"},
    {"Résumé", "Overview", "Resumen", "Übersicht"},
    {"Jeux", "Games", "Juegos", "Spiele"},
    {"Homebrew", "Homebrew", "Homebrew", "Homebrew"},
    {"Dossiers", "Folders", "Carpetas", "Ordner"},
    {"Réglages", "Settings", "Ajustes", "Einstellungen"},
    {"Carte SD", "SD card", "Tarjeta SD", "SD-Karte"},
    {"Mémoire console", "Console memory", "Memoria consola", "Konsolenspeicher"},
    {"Console", "Console", "Consola", "Konsole"},
    {"SD + console", "SD + console", "SD + consola", "SD + Konsole"},
    {"utilisés sur", "used of", "usados de", "belegt von"},
    {"sur", "of", "de", "von"},
    {"libres", "free", "libres", "frei"},
    {"Certains jeux n'ont pas pu être lus.", "Some games could not be read.", "No se pudieron leer algunos juegos.", "Einige Spiele konnten nicht gelesen werden."},
    {"La carte SD n'a pas pu être lue.", "The SD card could not be read.", "No se pudo leer la tarjeta SD.", "Die SD-Karte konnte nicht gelesen werden."},
    {"Aucun jeu installé", "No games installed", "No hay juegos instalados", "Keine Spiele installiert"},
    {"Impossible de lire la liste des jeux", "Could not read the game list", "No se pudo leer la lista de juegos", "Spieleliste konnte nicht gelesen werden"},
    {"Aucun homebrew trouvé", "No homebrew found", "No se encontró homebrew", "Kein Homebrew gefunden"},
    {"Dossier vide", "Empty folder", "Carpeta vacía", "Leerer Ordner"},
    {"Dossier illisible", "Unreadable folder", "Carpeta ilegible", "Ordner nicht lesbar"},
    {"Jeu", "Game", "Juego", "Spiel"},
    {"Mise à jour", "Update", "Actualización", "Update"},
    {"DLC", "DLC", "DLC", "DLC"},
    {"Overlays (Tesla / Ultrahand)", "Overlays (Tesla / Ultrahand)", "Overlays (Tesla / Ultrahand)", "Overlays (Tesla / Ultrahand)"},
    {"Packages Ultrahand", "Ultrahand packages", "Paquetes de Ultrahand", "Ultrahand-Pakete"},
    {"Lecture des jeux…", "Reading games…", "Leyendo juegos…", "Spiele werden gelesen…"},
    {"Analyse des fichiers…", "Scanning files…", "Analizando archivos…", "Dateien werden geprüft…"},
    {"Analyse en cours", "Scanning", "Analizando", "Analyse läuft"},
    {"Mode applet : si l'appli se ferme, lance-la en maintenant R sur un jeu.", "Applet mode: if the app closes, launch it by holding R on a game.",
     "Modo applet: si la app se cierra, ábrela manteniendo R sobre un juego.", "Applet-Modus: Falls die App sich schließt, beim Start eines Spiels R halten."},
    {"Retour", "Back", "Volver", "Zurück"},
    {"Ouvrir", "Open", "Abrir", "Öffnen"},
    {"Onglets", "Tabs", "Pestañas", "Tabs"},
    {"Actualiser", "Refresh", "Actualizar", "Neu laden"},
    {"Quitter", "Quit", "Salir", "Beenden"},
    {"Langue", "Language", "Idioma", "Sprache"},
    {"Automatique (langue de la console)", "Automatic (console language)", "Automático (idioma de la consola)", "Automatisch (Konsolensprache)"},
    {"Réglage non enregistré : écriture impossible sur la carte SD.", "Setting not saved: could not write to the SD card.",
     "Ajuste no guardado: no se pudo escribir en la tarjeta SD.", "Nicht gespeichert: SD-Karte nicht beschreibbar."},
    {"Tri : plus gros d'abord", "Sort: largest first", "Orden: mayor primero", "Sortierung: größte zuerst"},
    {"Tri : plus petits d'abord", "Sort: smallest first", "Orden: menor primero", "Sortierung: kleinste zuerst"},
    {"Tri : par nom", "Sort: by name", "Orden: por nombre", "Sortierung: nach Name"},
    {"Trier", "Sort", "Ordenar", "Sortieren"},
    {"Supprimer", "Delete", "Eliminar", "Löschen"},
    {"Annuler", "Cancel", "Cancelar", "Abbrechen"},
    {"OK", "OK", "OK", "OK"},
    {"Confirmer la suppression ?", "Confirm deletion?", "¿Confirmar la eliminación?", "Löschen bestätigen?"},
    {"Le jeu, sa mise à jour et ses DLC seront effacés. Tes sauvegardes sont gardées. Il faudra réinstaller le jeu pour y rejouer.", "The game, its update and its DLC will be erased. Your saves are kept. You will have to reinstall the game to play again.", "Se borrarán el juego, su actualización y sus DLC. Tus partidas se conservan. Tendrás que reinstalarlo para volver a jugar.", "Spiel, Update und DLCs werden gelöscht. Speicherstände bleiben erhalten. Zum Spielen musst du es neu installieren."},
    {"Ce fichier sera effacé définitivement : il n'y a pas de corbeille.", "This file will be permanently erased: there is no recycle bin.", "Este archivo se borrará definitivamente: no hay papelera.", "Diese Datei wird endgültig gelöscht: Es gibt keinen Papierkorb."},
    {"Ce dossier et tout son contenu seront effacés définitivement : il n'y a pas de corbeille. Nombre de fichiers :", "This folder and everything in it will be permanently erased: there is no recycle bin. Number of files:", "Esta carpeta y todo su contenido se borrarán definitivamente: no hay papelera. Número de archivos:", "Dieser Ordner und sein gesamter Inhalt werden endgültig gelöscht: Es gibt keinen Papierkorb. Anzahl der Dateien:"},
    {"Suppression en cours…", "Deleting…", "Eliminando…", "Wird gelöscht…"},
    {"N'éteins pas la console.", "Do not turn off the console.", "No apagues la consola.", "Schalte die Konsole nicht aus."},
    {"Problème de suppression", "Deletion problem", "Problema al eliminar", "Problem beim Löschen"},
    {"Ce jeu est en cours d'utilisation, ou il a servi à ouvrir le menu homebrew. Relance NX Storage en passant par un autre jeu.", "This game is in use, or was used to open the homebrew menu. Relaunch NX Storage through another game.", "Este juego está en uso o se usó para abrir el menú homebrew. Abre NX Storage desde otro juego.", "Dieses Spiel wird gerade verwendet oder diente zum Öffnen des Homebrew-Menüs. Starte NX Storage über ein anderes Spiel."},
    {"Il n'y a rien à supprimer.", "There is nothing to delete.", "No hay nada que eliminar.", "Es gibt nichts zu löschen."},
    {"Cet élément est protégé : sans lui, la console, tes jeux ou le CFW pourraient ne plus marcher.", "This item is protected: without it, the console, your games or the CFW could stop working.", "Este elemento está protegido: sin él, la consola, tus juegos o el CFW podrían dejar de funcionar.", "Dieses Element ist geschützt: Ohne es könnten Konsole, Spiele oder CFW nicht mehr funktionieren."},
    {"La console a renvoyé l'erreur", "The console returned error", "La consola devolvió el error", "Die Konsole meldet Fehler"},
    {"Thème", "Theme", "Tema", "Design"},
    {"Comme la console", "Same as console", "Como la consola", "Wie die Konsole"},
    {"Clair", "Light", "Claro", "Hell"},
    {"Sombre", "Dark", "Oscuro", "Dunkel"},
    {"Tri", "Sorting", "Orden", "Sortierung"},
    {"Plus gros d'abord", "Largest first", "Mayor primero", "Größte zuerst"},
    {"Plus petits d'abord", "Smallest first", "Menor primero", "Kleinste zuerst"},
    {"Par nom", "By name", "Por nombre", "Nach Name"},
    {"Page au démarrage", "Start page", "Página inicial", "Startseite"},
    {"Afficher les fichiers cachés", "Show hidden files", "Mostrar archivos ocultos", "Versteckte Dateien anzeigen"},
    {"Oui", "On", "Sí", "Ein"},
    {"Non", "Off", "No", "Aus"},
    {"Sauvegarde", "Save data", "Datos de guardado", "Speicherdaten"},
    {"Cache du jeu", "Game cache", "Caché del juego", "Spiel-Cache"},
    {"Aucune sauvegarde trouvée", "No save data found", "No se encontraron datos de guardado", "Keine Speicherdaten gefunden"},
    {"Choisir", "Select", "Elegir", "Auswählen"},
    {"Version", "Version", "Versión", "Version"},
    {"Cette place n'appartient à aucun fichier. La carte SD est découpée en blocs, et un petit fichier occupe toujours un bloc entier. C'est normal, il n'y a rien à nettoyer.", "This space does not belong to any file. The SD card is divided into blocks, and a small file always takes up a whole block. This is normal, there is nothing to clean up.", "Este espacio no pertenece a ningún archivo. La tarjeta SD se divide en bloques y un archivo pequeño siempre ocupa un bloque entero. Es normal, no hay nada que limpiar.", "Dieser Platz gehört zu keiner Datei. Die SD-Karte ist in Blöcke unterteilt, und eine kleine Datei belegt immer einen ganzen Block. Das ist normal, es gibt nichts aufzuräumen."},
    {"Lancer", "Launch", "Iniciar", "Starten"},
    {"Ouvrir le dossier", "Open folder", "Abrir carpeta", "Ordner öffnen"},
    {"Que veux-tu faire ?", "What do you want to do?", "¿Qué quieres hacer?", "Was möchtest du tun?"},
    {"Lancement impossible", "Could not launch", "No se pudo iniciar", "Start nicht möglich"},
    {"Ce fichier n'est pas un homebrew valide, ou il est abîmé.", "This file is not a valid homebrew app, or it is damaged.", "Este archivo no es un homebrew válido o está dañado.", "Diese Datei ist keine gültige Homebrew-App oder beschädigt."},
    {"NX Storage a été ouvert d'une façon qui ne permet pas de lancer un autre homebrew. Ouvre-le depuis le menu homebrew.", "NX Storage was opened in a way that cannot launch another homebrew app. Open it from the homebrew menu.", "NX Storage se abrió de una forma que no permite iniciar otro homebrew. Ábrelo desde el menú homebrew.", "NX Storage wurde so geöffnet, dass keine andere Homebrew-App gestartet werden kann. Öffne es über das Homebrew-Menü."},
};
const char* trIn(int l, int s) { return T[s][l]; }
const char* tr(int s) { return T[s][g_lang]; }
Settings loadSettings() {
    Settings r; FILE* f = fopen((std::string(platConfigDir()) + "/config.ini").c_str(), "r"); if (!f) return r;
    char b[128];
    while (fgets(b, sizeof b, f)) {
        if (!strncmp(b, "language=", 9)) for (int i = 0; i < L_COUNT; i++) if (!strncmp(b + 9, kCodes[i], 2)) r.lang = i;
        auto num = [&](const char* k, int lo, int hi, int& out) { size_t n = strlen(k); int v; if (!strncmp(b, k, n) && sscanf(b + n, "%d", &v) == 1 && v >= lo && v <= hi) out = v; };
        num("sort=", 0, 2, r.sort); num("theme=", -1, 1, r.theme); num("start=", 0, 4, r.start); num("hidden=", 0, 1, r.hidden);
    }
    fclose(f); return r;
}
bool saveSettings(const Settings& v) {
    std::string d = platConfigDir(); size_t cut = d.rfind('/');
    mkdir(d.substr(0, cut).c_str(), 0777); mkdir(d.c_str(), 0777);
    FILE* f = fopen((d + "/config.ini").c_str(), "w"); if (!f) return false;
    bool ok = fprintf(f, "language=%s\nsort=%d\ntheme=%d\nstart=%d\nhidden=%d\n", v.lang < 0 ? "auto" : kCodes[v.lang], v.sort, v.theme, v.start, v.hidden) > 0; return fclose(f) == 0 && ok;
}
void applyLang(int s) { g_lang = s < 0 ? platSystemLang() : s; }
