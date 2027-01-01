// Test PC : même code que la Switch, sur un vrai dossier + jeux fictifs. usage: pc <racine> <sortie>
#include "../source/app.hpp"
#include "../source/gfx.hpp"
#include "../source/sizes.hpp"
#include <filesystem>
#include <algorithm>
#include <SDL_image.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <sys/stat.h>
static std::string ROOT; static std::vector<char> font;
bool platInit(const char*) { return true; } void platBusy(bool) {} std::string platSelf() { return "/switch/NXStorage.nro"; } void platExit() {} bool platRunning() { return true; } bool platAppletMode() { return false; } void platInput(Input&) {}
std::vector<FontData> platFonts() { return {{font.data(), font.size()}}; }
bool platListDir(const std::string& p, std::vector<Entry>& o) {
    DIR* d = opendir((ROOT + p).c_str()); if (!d) return false;
    while (auto* e = readdir(d)) { std::string n = e->d_name; if (n == "." || n == "..") continue; struct stat s; if (lstat((ROOT + p + "/" + n).c_str(), &s)) continue; o.push_back({n, S_ISDIR(s.st_mode), S_ISDIR(s.st_mode) ? 0 : (uint64_t)s.st_size}); }
    closedir(d); return true;
}
static std::string CFG; const char* platConfigDir() { return CFG.c_str(); } int platSystemLang() { return L_FR; }
bool platDark() { return true; }
bool platRead(const std::string& p, uint64_t off, void* b, size_t n) { FILE* f = fopen((ROOT + p).c_str(), "rb"); if (!f) return false; bool ok = !fseek(f, off, SEEK_SET) && fread(b, 1, n, f) == n; fclose(f); return ok; }
static std::vector<uint8_t> jpg;
static const uint64_t G = 1ull << 30;
void platLoadSaves(Data& d, Progress&) { int i = 0; for (auto& g : d.games) { Save s; s.id = g.id; for (int l = 0; l < L_COUNT; l++) s.names[l] = g.names[l]; s.size = (++i * 7) << 20; s.sd = s.cache = i % 3 == 0; d.saves.push_back(s); } }
void platSpace(Data& d) { d.sdTotal = 90 * G; d.sdFree = 43 * G; d.nandTotal = 26 * G; d.nandFree = 21 * G; }
struct FG { uint64_t id; const char* n; double b, p, c; bool nand; };
static const std::vector<FG> ALL = {{1,"DOOM",14,8.3,0,0},{2,"Minecraft Dungeons",3.2,4.3,.4,0},{3,"Super Mario Odyssey™",5.2,.36,0,0},{4,"Quake II",2.7,.36,0,0},{5,"Portal",2.7,0,0,0},{6,"QUAKE",1.3,.32,0,0},{7,"Un jeu avec un nom vraiment très très long pour vérifier que le texte est bien coupé à la fin",.5,0,0,1}};
static std::vector<FG> FGS = ALL; static std::vector<Target> deleted; static uint32_t failWith = 0, runFail = 0; static std::string ranNro; static uint64_t ranGame = 0;
uint32_t platLaunchNro(const std::string& p) { if (runFail) return runFail; if (!validNro(p)) return ERR_NRO; ranNro = p; return 0; }
uint32_t platLaunchGame(uint64_t id) { if (runFail) return runFail; ranGame = id; return 0; }
void platLoadGames(Data& d, Progress&) {
    for (auto& x : FGS) { Game g; g.id = x.id; for (auto& q : g.names) q = x.n; g.base = x.b * G; g.patch = x.p * G; g.dlc = x.c * G; (x.nand ? g.nand : g.sd) = g.total(); if (x.id % 2) g.icon = jpg; if (!x.nand) { d.sdBase += g.base; d.sdPatch += g.patch; d.sdDlc += g.dlc; } d.games.push_back(g); }
}
uint32_t platDelete(const Target& t) {
    if (failWith) return failWith;
    deleted.push_back(t);
    if (t.act == ACT_PATH) {
        if (isProtected(t.parts, platSelf())) { puts("PROTEGE ATTEINT"); abort(); }
        assert(ROOT.find("fuzzsd") != std::string::npos);   // jamais ailleurs que dans une copie jetable
        std::error_code e; auto p = ROOT + joinPath(t.parts); if (t.dir) std::filesystem::remove_all(p, e); else std::filesystem::remove(p, e); return e ? 1 : 0;
    }
    for (size_t i = 0; i < FGS.size(); i++) if (FGS[i].id == t.id) { FGS.erase(FGS.begin() + i); return 0; }
    return 1;
}
static void testProtect() {
    std::string me = "/switch/NXStorage.nro"; using V = std::vector<std::string>; auto P = [&](V v) { return isProtected(v, me); };
    for (auto& v : std::vector<V>{{}, {"Nintendo"}, {"NINTENDO","Contents","x"}, {"emuMMC"}, {"emuMMC","RAW1","Nintendo","save"}, {"bootloader","hekate_ipl.ini"}, {"atmosphere"}, {"atmosphere","contents"}, {"atmosphere","contents","0100"}, {"atmosphere","crash_reports"}, {"atmosphere","kips","hoc.kip"}, {"Atmosphere","package3"},
        {"switch"}, {"switch",".overlays"}, {"switch",".packages"}, {"switch","NXStorage.nro"}, {"SWITCH","nxstorage.NRO"}, {"config"}, {"payload.bin"}, {"hbmenu.nro"}, {"hekate_ctcaer_6.nro"}, {"switch","..","Nintendo"}, {"a/b"}, {""}, {"."}}) assert(P(v));
    for (auto& v : std::vector<V>{{"switch","DBI"}, {"switch","NXStorage"}, {"switch",".overlays","x.ovl"}, {"switch","CyberFoil","offline_db"}, {"config","sys-clk"}, {"themes"}, {"film.mp4"}, {"atmosphere","crash_reports","a.log"}, {"Nintendo2"}}) assert(!P(v));
    assert(isProtected({"apps"}, "/apps/sub/NXStorage.nro") && isProtected({"apps","sub"}, "/apps/sub/NXStorage.nro") && !isProtected({"app"}, "/apps/sub/NXStorage.nro"));
}
static SDL_Surface* S; static SDL_Renderer* R;
static void shot(App& a, const std::string& f) { a.draw(); SDL_RenderPresent(R); IMG_SavePNG(S, f.c_str()); }
static void testSizes() {
    struct I { uint64_t s; bool has; };
    for (int n : {0, 1, 63, 64, 65, 128, 200}) {
        std::vector<I> all; uint64_t want = 0;
        for (int i = 0; i < n; i++) { all.push_back({(5ull << 30) + i, i % 5 != 0}); if (i % 5) want += all.back().s; }   // > 4 Go, 1 sur 5 absent
        uint64_t got = 1; bool ok = sumContents<I>(got, [&](I* b, int32_t m, int32_t st, int32_t* o) { *o = 0; while (*o < m && st + *o < n) { b[*o] = all[st + *o]; ++*o; } return true; }, [](const I& x) { return x.has ? x.s : 0; });
        assert(ok && got == want);
    }
    uint64_t g; assert(!sumContents<I>(g, [](I*, int32_t, int32_t, int32_t*) { return false; }, [](const I&) { return 1; }));
}
int main(int c, char** v) {
    testSizes(); testProtect();
    if (c < 3) return 2; ROOT = v[1]; std::string out = v[2]; CFG = out + "/cfg/nx-storage"; remove((CFG + "/config.ini").c_str()); assert(loadSettings().lang == -1); applyLang(-1); assert(g_lang == L_FR);
    FILE* f = fopen("/usr/share/fonts/noto/NotoSans-Regular.ttf", "rb"); assert(f); fseek(f, 0, SEEK_END); font.resize(ftell(f)); rewind(f); size_t rd = fread(font.data(), 1, font.size(), f); assert(rd == font.size()); fclose(f);
    S = SDL_CreateRGBSurfaceWithFormat(0, 1280, 720, 32, SDL_PIXELFORMAT_ARGB8888); R = SDL_CreateSoftwareRenderer(S); assert(R && gfxInit(R));
    if (c > 3 && *v[3]) { // icône de l'appli : une carte SD à moitié pleine
        rect(0, 0, 256, 256, {224,49,60,255}); SDL_Color w = {250,250,250,255}, dk = {45,45,45,255};
        for (int i = 0; i < 34; i++) rect(70, 44 + i, 116 - 34 + i, 1, w);
        rect(70, 78, 116, 134, w); for (int i = 0; i < 4; i++) rect(84 + i * 20, 58, 11, 26, dk);
        rect(84, 104, 88, 94, {205,205,205,255}); rect(84, 146, 88, 52, dk); SDL_RenderPresent(R);
        SDL_Surface* i = SDL_CreateRGBSurfaceWithFormat(0, 256, 256, 24, SDL_PIXELFORMAT_RGB24); SDL_Rect q = {0,0,256,256}; SDL_BlitSurface(S, &q, i, nullptr); IMG_SaveJPG(i, v[3], 92); return 0;
    }
    if (FILE* q = fopen("icon.jpg", "rb")) { jpg.resize(1 << 20); jpg.resize(fread(jpg.data(), 1, jpg.size(), q)); fclose(q); }
    App a; a.r = R; a.set = loadSettings(); a.applyTheme(); a.startScan(); a.draw(); while (!a.ready) SDL_Delay(1); a.update(Input()); assert(a.data);
    Data& d = *a.data; printf("TREE %llu FILES %u\n", (unsigned long long)d.root.size, a.prog.files.load());
    auto press = [&](bool Input::*b) { Input q; q.*b = true; a.update(q); };
    auto settle = [&] { for (int n = 0; a.dlg == App::D_BUSY || a.next; n++) { SDL_Delay(1); Input q; if (n > 20 && a.dlg != App::D_BUSY && a.dlg != App::D_NONE) { assert(a.dlg == App::D_PICK || a.dlg == App::D_MSG || a.dlg == App::D_ACT); q.b = true; } a.update(q); if (n > 3000) { printf("BLOQUE dlg=%d rc=%x\n", a.dlg, a.opRc); fflush(stdout); _Exit(3); } } };
    auto go = [&](int t) { a.setTab(t); a.side = false; a.lists[t] = List(); };
    auto sh = [&](const char* n) { for (int i = 0; i < 12; i++) a.draw(); shot(a, out + "/" + n + ".png"); };
    // chaque catégorie : somme exacte, et ouverture du bon contenu
    uint64_t sum = 0; for (auto& i : d.items) { const Node* n = nodeAt(d.root, i.parts); assert(n && n->size == i.size); sum += i.size; } assert(sum == d.root.size);
    sh("1-resume"); a.side = false; assert(a.tab == T_HOME);
    for (int k : a.cats()) {
        go(T_HOME); auto v = a.cats(); a.lists[T_HOME].sel = std::find(v.begin(), v.end(), k) - v.begin(); press(&Input::a);
        if (k <= C_DLC) assert(a.tab == T_GAMES); else if (k == C_SAVES) assert(a.tab == T_SAVES); else if (k == C_HOMEBREW) assert(a.tab == T_BREW);
        else if (k == C_UNKNOWN) { assert(a.dlg == App::D_MSG); sh("2-nonclasse"); press(&Input::b); assert(a.tab == T_HOME); }
        else {
            assert(a.tab == T_FILES && a.cat == k && !(a.dir.empty() && !a.catList)); uint64_t t = 0; for (auto& f : a.files) t += f.n->size;
            uint64_t want = 0; for (auto& i : d.items) if (i.cat == k) want += i.size; assert(t == want);
            sh(k == C_SYSTEM ? "3-systeme" : k == C_ALBUM ? "4-captures" : "4-autre");
            if (a.catList) { size_t n = a.files.size(); int s = -1; for (size_t i = 0; i < n; i++) if (a.files[i].n->dir) { s = i; break; } if (s >= 0) { a.lists[T_FILES].sel = s; Parts p = a.files[s].parts; press(&Input::a); assert(a.dir == p && !a.catList); press(&Input::b); assert(a.catList && a.files.size() == n && a.lists[T_FILES].sel == s); } }
            press(&Input::b); assert(a.tab == T_HOME && a.cat == -1);
        }
    }
    // homebrew : nom et icône lus dans un vrai .nro, pas de « ._ »
    bool ic = false; for (auto& b : d.brew) { assert(b.parts.back().rfind("._", 0) != 0); if (b.parts.back() == "sys-clk-manager.nro") { ic = b.icon.size() > 1000 && b.icon[0] == 0xFF && b.name.find("sys-clk") != std::string::npos; } } assert(ic);
    go(T_GAMES); sh("5-jeux"); go(T_SAVES); sh("6-sauvegardes"); go(T_BREW); sh("7-homebrew"); go(T_FILES); sh("8-fichiers"); go(T_SET); sh("9-reglages");
    // homebrew -> dossier, retour jusqu'au menu
    go(T_BREW); for (size_t i = 0; i < d.brew.size(); i++) if (d.brew[i].parts.back() == "DBI") a.lists[T_BREW].sel = i;
    press(&Input::a); assert(a.dlg == App::D_ACT && a.opts.size() == 3); sh("15-lancer"); press(&Input::down); press(&Input::a); assert(a.dlg == App::D_NONE && ranNro.empty() && a.tab == T_FILES && a.dir.size() == 2 && a.dir[1] == "DBI"); press(&Input::b); press(&Input::b); assert(a.dir.empty() && !a.side); press(&Input::b); assert(a.side);
    // lancement : .nro seul, .nro abîmé, annulation, depuis Fichiers, jeu, erreurs
    go(T_BREW); auto pick = [&](const char* n) { for (size_t i = 0; i < a.data->brew.size(); i++) if (a.data->brew[i].parts.back() == n) a.lists[T_BREW].sel = i; };
    pick("sys-clk-manager.nro"); press(&Input::a); assert(a.opts.size() == 2); press(&Input::down); press(&Input::a); assert(a.dlg == App::D_NONE && ranNro.empty() && !a.quit);
    press(&Input::a); press(&Input::b); assert(ranNro.empty() && !a.quit); press(&Input::a); press(&Input::a); assert(a.quit && ranNro == "/switch/sys-clk-manager.nro"); a.quit = false; ranNro.clear();
    pick("PPSSPP.nro"); press(&Input::a); press(&Input::a); assert(!a.quit && ranNro.empty() && a.dlg == App::D_MSG && a.dInfo == tr(S_E_NRO)); sh("16-erreur"); press(&Input::a);
    pick("vide"); press(&Input::a); assert(a.dlg == App::D_NONE && a.tab == T_FILES && a.dir.back() == "vide");
    a.showDir({"switch"}); for (size_t i = 0; i < a.files.size(); i++) if (a.files[i].n->name == "sys-clk-manager.nro") a.lists[T_FILES].sel = i;
    press(&Input::a); assert(a.dlg == App::D_ACT); press(&Input::a); assert(a.quit && ranNro == "/switch/sys-clk-manager.nro"); a.quit = false;
    go(T_GAMES); press(&Input::a); assert(a.dlg == App::D_ACT && !ranGame); press(&Input::a); assert(ranGame == a.data->games[0].id && !a.quit && a.dlg == App::D_NONE);
    runFail = 0x1234; press(&Input::a); press(&Input::a); assert(a.dlg == App::D_MSG && !a.quit); press(&Input::a); runFail = ERR_LOADER; go(T_BREW); pick("sys-clk-manager.nro"); press(&Input::a); press(&Input::a); assert(!a.quit && a.dInfo == tr(S_E_LOADER)); press(&Input::a); runFail = 0; a.leaveCat();
    // réglages : chaque choix est enregistré
    go(T_SET); a.lists[T_SET].sel = 1; press(&Input::a); assert(a.dlg == App::D_PICK); sh("10-choix"); a.dsel = 1; press(&Input::a); assert(a.set.theme == 0 && loadSettings().theme == 0);
    a.lists[T_SET].sel = 3; press(&Input::a); a.dsel = 2; press(&Input::a); assert(loadSettings().start == 2); a.lists[T_SET].sel = 4; press(&Input::a); assert(a.dlg == App::D_NONE && loadSettings().hidden == 0);
    for (int l = 0; l < L_COUNT; l++) {
        go(T_SET); press(&Input::a); a.dsel = l + 1; press(&Input::a); assert(g_lang == l && loadSettings().lang == l && !a.saveErr); for (int s = 0; s < S_COUNT; s++) assert(tr(s) && *tr(s));
        for (int s : {S_TAB0, S_TAB1, S_CAT4, S_TAB2, S_TAB3, S_TAB4}) { if (textW(tr(s), 22) > 204) { printf("LARGE %s\n", tr(s)); assert(0); } }
        for (int t = 0; t < T_COUNT; t++) { go(t); a.draw(); for (auto& b : a.foot) assert(b.x >= 0 && b.x + b.w <= 1280); }
        go(T_HOME); sh(("11-clair-" + std::to_string(l)).c_str());
    }
    go(T_GAMES); sh("12-clair-jeux"); { std::string keep = CFG; CFG = "/proc/nope/x"; go(T_SET); a.lists[T_SET].sel = 4; press(&Input::a); assert(a.saveErr); CFG = keep; press(&Input::a); press(&Input::a); assert(!a.saveErr); }
    a.set = Settings(); applyLang(-1); a.applyTheme(); saveSettings(a.set); a.resort(true);
    // tri
    go(T_GAMES); assert(a.data->games[0].id == 1); press(&Input::y); assert(a.data->games[0].id == 7 && loadSettings().sort == SORT_SMALL); press(&Input::y); assert(a.data->games[1].id == 2); press(&Input::y); assert(a.set.sort == SORT_BIG);
    // suppression d'un jeu entier : annulation par défaut, puis confirmation ; jamais de mise à jour seule
    press(&Input::minus); assert(a.dlg == App::D_CONFIRM && a.dsel == 0 && a.target.act == ACT_GAME && a.dSize == a.data->games[0].total()); sh("14-confirmer"); press(&Input::a); assert(a.dlg == App::D_NONE && deleted.empty());
    press(&Input::minus); press(&Input::b); assert(a.dlg == App::D_NONE && deleted.empty());
    failWith = ERR_RUNNING; press(&Input::minus); press(&Input::right); press(&Input::a); while (a.dlg == App::D_BUSY) { SDL_Delay(1); a.update(Input()); } assert(a.dlg == App::D_MSG); press(&Input::a); settle(); failWith = 0; assert(a.data->games[0].id == 1);
    press(&Input::minus); press(&Input::right); press(&Input::a); assert(a.dlg == App::D_BUSY); a.draw(); press(&Input::plus); assert(!a.quit); settle();
    assert(deleted.size() == 1 && deleted[0].act == ACT_GAME && deleted[0].id == 1); for (auto& g : a.data->games) assert(g.id != 1);
    // un toucher ne peut pas viser un bouton de la fenêtre précédente (ici : un choix de réglage, puis une confirmation)
    go(T_SET); press(&Input::a); a.draw(); assert(a.dlg == App::D_PICK && !a.dbox.empty()); { size_t before = deleted.size(); press(&Input::b); assert(a.dbox.empty()); go(T_GAMES); press(&Input::minus); assert(a.dlg == App::D_CONFIRM && a.dbox.empty()); Input t; t.touch = true; t.tx = 860; t.ty = 400; a.update(t); a.update(Input()); assert(a.dlg == App::D_CONFIRM && deleted.size() == before); press(&Input::b); }
    // sauvegardes : jamais supprimables ; dossiers protégés ; suppression dans /switch
    go(T_SAVES); press(&Input::minus); assert(a.dlg == App::D_NONE); go(T_FILES); assert(a.files[0].n->name == "emuMMC"); press(&Input::minus); assert(a.dlg == App::D_MSG); press(&Input::b);
    for (size_t i = 0; i < a.files.size(); i++) if (a.files[i].n->name == "switch") a.lists[T_FILES].sel = i;
    press(&Input::a); std::string vic = a.files[0].n->name; press(&Input::minus); assert(a.dlg == App::D_CONFIRM); press(&Input::right); press(&Input::a); settle();
    assert(a.dir == Parts{"switch"} && deleted.size() == 2); for (auto& f : a.files) assert(f.n->name != vic);
    srand(c > 4 ? atoi(v[4]) : 1); 
    for (int i = 0; i < 40000; i++) {
        Input q; int k = rand() % 20; bool* b[] = {&q.up,&q.down,&q.left,&q.right,&q.a,&q.b,&q.l,&q.r,&q.y,&q.minus,&q.right,&q.a};
        if (k < 12) *b[k] = true; else if (k < 18) { q.touch = true; q.tx = rand() % 1280; q.ty = rand() % 720; } else if (k == 18 && rand() % 20 == 0) q.x = true;
        a.update(q); a.quit = false; if (i % 20 == 0) a.draw(); if (rand() % 50 == 0) settle(); if (a.dlg == App::D_NONE) assert(a.lists[a.tab].sel >= 0);
        if (FGS.size() < 3) FGS = ALL;
    }
    if (a.dlg != App::D_BUSY) a.dlg = App::D_NONE;
    settle(); printf("FUZZ effacements=%zu\nOK\n", deleted.size());
    a.stop(); gfxExit(); return 0;
}
