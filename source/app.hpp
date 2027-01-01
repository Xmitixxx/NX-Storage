#pragma once
#include <SDL.h>
#include <map>
#include <memory>
#include <thread>
#include <vector>
#include "core.hpp"
#include "platform.hpp"

enum Tab { T_HOME, T_GAMES, T_SAVES, T_BREW, T_FILES, T_SET, T_COUNT };
struct List { int sel = 0; float scroll = 0; };
struct Box { int x, y, w, h, id; };
using Parts = std::vector<std::string>;

struct App {
    SDL_Renderer* r = nullptr; bool quit = false;
    Settings set; bool saveErr = false;

    // analyse
    std::unique_ptr<Data> data, next; Progress prog; std::atomic<bool> ready{false}; std::thread th;
    void startScan(); void finish(); void stop();

    // navigation : menu de gauche (side) ou contenu
    int tab = T_HOME; bool side = true; List lists[T_COUNT];
    void setTab(int t); void goBack(); void activate(); void clamp(bool follow); int count() const;

    // onglet Fichiers : un dossier, ou la liste des éléments d'une catégorie
    struct FileRow { const Node* n; Parts parts; };
    std::vector<FileRow> files; Parts dir; std::vector<List> back;
    int cat = -1; bool catList = false, fromList = false; size_t base = 0;
    void openDir(const Parts& p); void showDir(Parts p); void openCat(int c); void leaveCat(); void rebuildFiles();

    // réglages
    std::vector<std::string> choices(int row, int& cur) const; void applyChoice(int row, int i); void applyTheme(); void resort(bool top);

    // fenêtres
    enum Dlg { D_NONE, D_PICK, D_ACT, D_CONFIRM, D_BUSY, D_MSG } dlg = D_NONE;
    std::vector<std::string> opts; std::string runNro; uint64_t runGame = 0; Parts runDir; int dsel = 0, pickRow = 0, dHead = 0; std::string dTitle, dInfo; uint64_t dSize = 0;
    Target target; std::atomic<bool> opDone{false}; uint32_t opRc = 0;
    void handleDlg(const Input& in); void askDelete(); void confirm(); void askRun(const std::string& title, const std::string& nro, uint64_t game, const Parts& folder); void run(int i); void fail(uint32_t rc); void info(int head, const std::string& title, const std::string& body);

    void update(const Input& in); void handle(const Input& in);
    bool touching = false, dragging = false; int t0x = 0, t0y = 0, tly = 0; std::vector<Box> foot, dbox;

    std::map<std::string, SDL_Texture*> icons; int loaded = 0;
    SDL_Texture* icon(const std::string& key, const std::vector<uint8_t>& jpg); void dropIcons();
    std::vector<int> cats() const;
    void draw(); void drawSide(); void drawFooter(); void drawDlg();
    void drawHome(); void drawGames(); void drawSaves(); void drawBrew(); void drawFiles(); void drawSettings();
};
