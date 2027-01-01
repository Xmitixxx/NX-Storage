#pragma once
enum Lang { L_FR, L_EN, L_ES, L_DE, L_COUNT };
enum Str {
    S_CAT0, S_CAT1, S_CAT2, S_CAT3, S_CAT4, S_CAT5, S_CAT6, S_CAT7, S_CAT8, S_CAT9,   // même ordre que Cat
    S_TAB0, S_TAB1, S_TAB2, S_TAB3, S_TAB4,
    S_SD, S_CONSOLE_MEM, S_CONSOLE, S_SD_AND_CONSOLE, S_USED_OF, S_OF, S_FREE,
    S_WARN_GAMES, S_WARN_FILES, S_NO_GAMES, S_ERR_GAMES, S_NO_BREW, S_EMPTY, S_UNREADABLE,
    S_GAME, S_UPDATE, S_DLC, S_OVERLAYS, S_PACKAGES,
    S_READ_GAMES, S_READ_FILES, S_SCANNING, S_APPLET,
    S_BACK, S_OPEN, S_TABS, S_REFRESH, S_QUIT, S_LANGUAGE, S_AUTO, S_SAVE_ERR,
    S_SORT_BIG, S_SORT_SMALL, S_SORT_NAME, S_SORT, S_DELETE, S_CANCEL, S_OK, S_SURE, S_INFO_GAME, S_INFO_FILE, S_INFO_DIR, S_BUSY, S_BUSY2, S_FAILED, S_E_RUNNING, S_E_NOTHING, S_E_PROTECTED, S_E_CODE,
    S_THEME, S_THEME_AUTO, S_LIGHT, S_DARK, S_SORTING, S_BIG, S_SMALL, S_NAME, S_START, S_HIDDEN, S_ON, S_OFF, S_SAVE, S_CACHE, S_NO_SAVES, S_CHOOSE, S_VERSION, S_INFO_UNKNOWN,
    S_LAUNCH, S_OPEN_DIR, S_WHAT, S_RUN_ERR, S_E_NRO, S_E_LOADER,
    S_COUNT
};
extern int g_lang;                       // langue affichée
extern const char* const kLangNames[L_COUNT];
const char* tr(int s);
const char* trIn(int lang, int s);
struct Settings {
    int lang = -1;       // -1 = langue de la console
    int sort = 0;        // voir Sort
    int theme = -1;      // -1 = comme la console, 0 clair, 1 sombre
    int start = 0;       // onglet au démarrage
    int hidden = 1;      // montrer les fichiers dont le nom commence par un point
};
Settings loadSettings();
bool saveSettings(const Settings& s);
void applyLang(int setting);
