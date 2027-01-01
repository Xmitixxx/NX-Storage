#include "app.hpp"
#include "gfx.hpp"
#include <SDL_image.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Couleurs des menus de la console, en clair et en sombre.
struct Theme { SDL_Color bg, side, fg, dim, line, acc, sel, warn, shade; };
static const Theme DARK = {{45,45,45,255}, {50,50,50,255}, {255,255,255,255}, {165,165,165,255}, {77,77,77,255}, {0,255,200,255}, {31,34,35,255}, {255,178,64,255}, {0,0,0,150}};
static const Theme LIGHT = {{235,235,235,255}, {240,240,240,255}, {45,45,45,255}, {120,120,120,255}, {205,205,205,255}, {50,80,240,255}, {253,253,253,255}, {190,90,0,255}, {0,0,0,110}};
static Theme C = DARK;
static const SDL_Color CC[C_COUNT] = {{224,49,60,255},{240,138,44,255},{238,194,60,255},{150,150,150,255},{84,166,96,255},
    {62,160,190,255},{62,112,206,255},{128,94,166,255},{164,126,86,255},{112,112,112,255}};
static const int TAB_STR[T_COUNT] = {S_TAB0, S_TAB1, S_CAT4, S_TAB2, S_TAB3, S_TAB4};
static const int TOP_[T_COUNT] = {240, 92, 92, 92, 138, 92}, ROW[T_COUNT] = {50, 92, 78, 78, 56, 68};
static const int HEAD = 80, FOOT = 648, SIDE = 300, X = 340, W = 892, SY = 104, SH = 62, SETTINGS = 5;
static int top(int t) { return TOP_[t]; }
static int view(int t) { return FOOT - 4 - TOP_[t]; }

void App::applyTheme() { C = (set.theme < 0 ? platDark() : set.theme == 1) ? DARK : LIGHT; }
void App::dropIcons() { for (auto& i : icons) if (i.second) SDL_DestroyTexture(i.second); icons.clear(); }

// ---------- Analyse
void App::startScan() {
    stop(); prog.stop = false; prog.files = 0; prog.bytes = 0; prog.phase = 0; ready = false; next.reset(new Data);
    th = std::thread([this] { scanAll(*next, prog); ready = true; });
}
void App::stop() { prog.stop = true; if (th.joinable()) th.join(); }
void App::finish() {
    th.join(); ready = false; dropIcons(); files.clear(); data = std::move(next);
    sortData(*data, set.sort); rebuildFiles(); int t = tab; for (tab = 0; tab < T_COUNT; tab++) clamp(true);
    tab = t;
}
void App::resort(bool toTop) {
    if (!data) return;
    files.clear(); sortData(*data, set.sort); rebuildFiles();
    if (toTop) { for (int i : {T_GAMES, T_SAVES, T_BREW, T_FILES}) lists[i] = List(); for (auto& l : back) l = List(); }
}

// ---------- Listes
std::vector<int> App::cats() const {
    std::vector<int> v; for (int i = 0; i < C_COUNT; i++) if (data->cat[i]) v.push_back(i);
    std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return data->cat[a] > data->cat[b]; }); return v;
}
int App::count() const {
    if (tab == T_SET) return SETTINGS;
    if (!data) return 0;
    switch (tab) { case T_HOME: return cats().size(); case T_GAMES: return data->games.size(); case T_SAVES: return data->saves.size(); case T_BREW: return data->brew.size(); default: return files.size(); }
}
void App::clamp(bool follow) {
    List& l = lists[tab]; int n = count(), rh = ROW[tab], vh = view(tab); l.sel = std::max(0, std::min(l.sel, n - 1));
    if (follow) { if (l.sel * rh < l.scroll) l.scroll = l.sel * rh; if ((l.sel + 1) * rh > l.scroll + vh) l.scroll = (l.sel + 1) * rh - vh; }
    l.scroll = std::max(0.f, std::min(l.scroll, (float)std::max(0, n * rh - vh)));
}

// ---------- Fichiers
void App::rebuildFiles() {
    files.clear(); if (!data) return;
    auto show = [&](const Node& n) { return set.hidden || n.name[0] != '.'; };
    if (catList) {
        for (auto& i : data->items) if (i.cat == cat) if (const Node* n = nodeAt(data->root, i.parts)) if (show(*n)) files.push_back({n, i.parts});
        std::sort(files.begin(), files.end(), [&](const FileRow& a, const FileRow& b) { return before(a.n->size, a.n->name, b.n->size, b.n->name, set.sort); });
        return;
    }
    const Node* d = nodeAt(data->root, dir);
    while (!d || !d->dir) { dir.pop_back(); if (!back.empty()) back.pop_back(); lists[T_FILES] = List(); if (dir.size() < base) { cat = -1; base = 0; fromList = false; } d = nodeAt(data->root, dir); }   // dossier disparu : on remonte
    for (auto& c : d->children) if (show(c)) { Parts p = dir; p.push_back(c.name); files.push_back({&c, p}); }
}
void App::openDir(const Parts& p) {
    Parts q = p; back.push_back(lists[T_FILES]); lists[T_FILES] = List();
    if (catList) { catList = false; fromList = true; base = q.size(); }
    dir = q; rebuildFiles();
}
void App::leaveCat() { cat = -1; catList = fromList = false; base = 0; dir.clear(); back.clear(); lists[T_FILES] = List(); rebuildFiles(); }
// Ouvre ce que contient une catégorie, et non la racine de la carte.
void App::openCat(int c) {
    if (c <= C_DLC) { setTab(T_GAMES); side = false; return; }
    if (c == C_SAVES) { setTab(T_SAVES); side = false; return; }
    if (c == C_HOMEBREW) { setTab(T_BREW); side = false; return; }
    std::vector<const CatItem*> v; for (auto& i : data->items) if (i.cat == c) v.push_back(&i);
    if (c == C_UNKNOWN || v.empty()) { info(S_CAT0 + c, fmtSize(data->cat[c]), tr(S_INFO_UNKNOWN)); return; }
    setTab(T_FILES); leaveCat(); cat = c; side = false; const Node* n = nodeAt(data->root, v[0]->parts);
    if (v.size() == 1 && n && n->dir) { dir = v[0]->parts; base = dir.size(); } else catList = true;
    rebuildFiles();
}

// ---------- Navigation
void App::setTab(int t) { t = (t + T_COUNT) % T_COUNT; if (tab == T_FILES && t != T_FILES && cat >= 0) leaveCat(); tab = t; clamp(false); }
void App::goBack() {
    if (side) return;
    if (tab == T_FILES) {
        auto pop = [&] { lists[T_FILES] = back.empty() ? List() : back.back(); if (!back.empty()) back.pop_back(); };
        if (cat >= 0 && (catList || dir.size() <= base)) {
            if (!catList && fromList) { catList = true; fromList = false; dir.clear(); pop(); rebuildFiles(); clamp(true); return; }
            leaveCat(); tab = T_HOME; return;
        }
        if (!dir.empty()) { dir.pop_back(); pop(); rebuildFiles(); clamp(true); return; }
    }
    side = true;
}
void App::showDir(Parts p) { setTab(T_FILES); leaveCat(); side = false; for (size_t i = 1; i <= p.size(); i++) openDir(Parts(p.begin(), p.begin() + i)); }
void App::activate() {
    if (!count()) return;
    int s = lists[tab].sel;
    if (tab == T_HOME) openCat(cats()[s]);
    else if (tab == T_GAMES) askRun(data->games[s].names[g_lang], "", data->games[s].id, {});
    else if (tab == T_BREW) { const Brew& b = data->brew[s]; if (b.nro.empty()) showDir(b.parts); else askRun(b.name, b.nro, 0, b.dir ? b.parts : Parts()); }
    else if (tab == T_FILES) { if (files[s].n->dir) { Parts p = files[s].parts; openDir(p); } else if (isNro(files[s].n->name)) askRun(files[s].n->name, joinPath(files[s].parts), 0, {}); }
    else if (tab == T_SET) {
        int cur = 0; auto v = choices(s, cur); pickRow = s;
        if (v.size() == 2) { applyChoice(s, !cur); return; }
        opts = v; dsel = cur; dlg = D_PICK;
    }
}

// ---------- Réglages
static const int SET_STR[SETTINGS] = {S_LANGUAGE, S_THEME, S_SORTING, S_START, S_HIDDEN};
std::vector<std::string> App::choices(int row, int& cur) const {
    switch (row) {
        case 0: cur = set.lang + 1; return {tr(S_AUTO), kLangNames[0], kLangNames[1], kLangNames[2], kLangNames[3]};
        case 1: cur = set.theme + 1; return {tr(S_THEME_AUTO), tr(S_LIGHT), tr(S_DARK)};
        case 2: cur = set.sort; return {tr(S_BIG), tr(S_SMALL), tr(S_NAME)};
        case 3: cur = set.start; return {tr(TAB_STR[0]), tr(TAB_STR[1]), tr(TAB_STR[2]), tr(TAB_STR[3]), tr(TAB_STR[4])};
        default: cur = set.hidden; return {tr(S_OFF), tr(S_ON)};
    }
}
void App::applyChoice(int row, int i) {
    int cur; if (i < 0 || i >= (int)choices(row, cur).size()) return;
    switch (row) { case 0: set.lang = i - 1; applyLang(set.lang); resort(false); break; case 1: set.theme = i - 1; applyTheme(); break; case 2: set.sort = i; resort(true); break; case 3: set.start = i; break; default: set.hidden = i; rebuildFiles(); lists[T_FILES] = List(); }
    saveErr = !saveSettings(set);
}

// ---------- Lancement : toujours par un choix, car l'appli se ferme
void App::askRun(const std::string& title, const std::string& nro, uint64_t game, const Parts& folder) {
    dTitle = title; runNro = nro; runGame = game; runDir = folder; opts = {tr(S_LAUNCH)}; if (!folder.empty()) opts.push_back(tr(S_OPEN_DIR));
    opts.push_back(tr(S_CANCEL)); dsel = 0; dlg = D_ACT;
}
void App::run(int i) {
    dlg = D_NONE; if (i == 1 && !runDir.empty()) { showDir(runDir); return; }
    if (i != 0) return;
    uint32_t rc = runGame ? platLaunchGame(runGame) : platLaunchNro(runNro);
    if (!rc) { quit = !runGame; return; }          // pour un jeu, c'est la console qui nous ferme
    char c[16]; snprintf(c, sizeof c, "0x%X", (unsigned)rc);
    info(S_RUN_ERR, dTitle, rc == ERR_NRO ? tr(S_E_NRO) : rc == ERR_LOADER ? tr(S_E_LOADER) : std::string(tr(S_E_CODE)) + " " + c + ".");
}

// ---------- Suppression : confirmation, puis effacement dans un fil séparé
void App::info(int head, const std::string& title, const std::string& body) { dHead = head; dTitle = title; dInfo = body; dlg = D_MSG; dsel = 0; }
void App::askDelete() {
    if (!data || next || side || !count()) return;
    int s = lists[tab].sel; target = Target(); dsel = 0;
    if (tab == T_GAMES) {
        const Game& g = data->games[s]; target.act = ACT_GAME; target.id = g.id; dTitle = g.names[g_lang]; dSize = g.total(); dInfo = tr(S_INFO_GAME); dlg = D_CONFIRM; return;
    }
    if (tab == T_BREW) target.parts = data->brew[s].parts; else if (tab == T_FILES) target.parts = files[s].parts; else return;
    const Node* n = nodeAt(data->root, target.parts); if (!n) return;
    target.act = ACT_PATH; target.dir = n->dir; dTitle = joinPath(target.parts); dSize = n->size;
    if (isProtected(target.parts, platSelf())) { fail(ERR_PROTECTED); return; }
    dInfo = n->dir ? std::string(tr(S_INFO_DIR)) + " " + std::to_string(countFiles(*n)) : tr(S_INFO_FILE); dlg = D_CONFIRM;
}
void App::confirm() {
    if (next || th.joinable()) { dlg = D_NONE; return; }   // jamais pendant une analyse
    dlg = D_BUSY; opDone = false; platBusy(true);
    th = std::thread([this] { opRc = platDelete(target); opDone = true; });
}
void App::fail(uint32_t rc) {
    char c[16]; snprintf(c, sizeof c, "0x%X", (unsigned)rc);
    info(S_FAILED, dTitle, rc == ERR_RUNNING ? tr(S_E_RUNNING) : rc == ERR_NOTHING ? tr(S_E_NOTHING) : rc == ERR_PROTECTED ? tr(S_E_PROTECTED)
        : std::string(tr(S_E_CODE)) + " " + c + ".");
}
// Confirmation : 0 = Annuler (par défaut), 1 = Supprimer.
void App::handleDlg(const Input& in) {
    int n = dlg == D_PICK || dlg == D_ACT ? (int)opts.size() : dlg == D_CONFIRM ? 2 : 1;
    if (in.up || in.left) dsel = std::max(0, dsel - 1);
    if (in.down || in.right) dsel = std::min(n - 1, dsel + 1);
    if (in.b) { dlg = D_NONE; return; }
    if (!in.a) return;
    if (dlg == D_ACT) run(dsel); else if (dlg == D_PICK) { dlg = D_NONE; applyChoice(pickRow, dsel); } else if (dlg == D_CONFIRM && dsel == 1) confirm(); else dlg = D_NONE;
}

// ---------- Commandes
void App::handle(const Input& in) {
    if (in.plus) { quit = true; return; }
    if (!data) return;
    if (in.x && !next) { startScan(); return; }
    if (in.y && tab >= T_GAMES && tab <= T_FILES) { set.sort = (set.sort + 1) % SORT_COUNT; saveErr = !saveSettings(set); resort(true); return; }
    if (in.minus) { askDelete(); return; }
    if (in.l) { setTab(tab - 1); return; }
    if (in.r) { setTab(tab + 1); return; }
    if (side) {
        if (in.up && tab > 0) setTab(tab - 1);
        if (in.down && tab < T_COUNT - 1) setTab(tab + 1);
        if ((in.a || in.right) && count()) { side = false; clamp(true); }
        return;
    }
    List& l = lists[tab];
    if (in.up) { l.sel--; clamp(true); }
    if (in.down) { l.sel++; clamp(true); }
    if (in.left) side = true; else if (in.a) activate(); else if (in.b) goBack();
}
void App::update(const Input& in) {
    if (dlg == D_BUSY) {                  // aucune commande tant que l'effacement n'est pas fini
        if (!opDone) return;
        th.join(); platBusy(false); touching = false; dlg = D_NONE; if (opRc) fail(opRc);
        startScan(); return;
    }
    if (ready && dlg == D_NONE) finish();
    // Les boutons tactiles d'une fenêtre ne valent que pour elle : on les oublie dès qu'elle change.
    const Dlg was = dlg; const bool modal = was != D_NONE;
    struct Forget { App& a; Dlg d; ~Forget() { if (a.dlg != d) a.dbox.clear(); } } forget{*this, was};
    if (modal) handleDlg(in); else handle(in);
    if (quit || !data || dlg == D_BUSY) return;
    if (!side && !count()) side = true;
    if (dlg != was) { touching = false; return; }   // fenêtre changée à l'instant : on ignore le toucher en cours
    if (in.touch) {
        if (!touching) { touching = true; dragging = false; t0x = in.tx; t0y = tly = in.ty; }
        if (std::abs(in.ty - t0y) > 14) dragging = true;
        if (dragging && !modal && t0x >= SIDE) { lists[tab].scroll -= in.ty - tly; clamp(false); }
        tly = in.ty; return;
    }
    if (!touching) return;
    touching = false; if (dragging) return;
    auto hit = [&](const std::vector<Box>& v) { for (auto& b : v) if (t0x >= b.x && t0x < b.x + b.w && t0y >= b.y && t0y < b.y + b.h) return b.id; return -1; };
    if (modal) { int i = hit(dbox); if (i >= 0) { dsel = i; Input a; a.a = true; handleDlg(a); } return; }
    if (t0y >= FOOT) {
        Input v; switch (hit(foot)) { case 0: v.b = true; break; case 1: v.a = true; break; case 3: v.y = true; break; case 4: v.minus = true; break; case 5: v.x = true; break; case 6: v.plus = true; break; default: return; }
        handle(v);
    } else if (t0x < SIDE) { int t = (t0y - SY) / SH; if (t0y >= SY && t < T_COUNT) { setTab(t); side = count() == 0; } }
    else if (t0y >= top(tab)) {
        int i = (t0y - top(tab) + (int)lists[tab].scroll) / ROW[tab]; if (i >= count()) return;
        bool again = !side && lists[tab].sel == i; lists[tab].sel = i; side = false;
        if (tab == T_HOME || tab == T_SET || again) activate();     // ailleurs : 1er appui = choisir, 2e = ouvrir
    }
}

// ---------- Dessin
SDL_Texture* App::icon(const std::string& key, const std::vector<uint8_t>& jpg) {
    auto it = icons.find(key); if (it != icons.end()) return it->second;
    if (jpg.empty()) return nullptr;
    if (loaded >= 2) return nullptr;      // deux images par trame, pour rester fluide
    loaded++; SDL_Texture* t = nullptr;
    if (SDL_Surface* s = IMG_Load_RW(SDL_RWFromConstMem(jpg.data(), jpg.size()), 1)) { t = SDL_CreateTextureFromSurface(r, s); SDL_FreeSurface(s); }
    return icons[key] = t;
}
static void cursor(float x, float y, float w, float h) {
    float k = 0.5f + 0.5f * std::sin(SDL_GetTicks() / 260.f); auto m = [&](int a, int b) { return (Uint8)(a + (b - a) * k); };
    rrect(x, y, w, h, 3, {m(13, 128), m(182, 245), m(213, 225), 255}); rect(x + 4, y + 4, w - 8, h - 8, C.sel);
}
static void folder(float x, float y) { SDL_Color c = {214, 168, 84, 255}; rect(x, y, 12, 5, c); rect(x, y + 4, 28, 19, c); rect(x, y + 8, 28, 1, {170, 128, 56, 255}); }
static void sheet(float x, float y) { rect(x + 4, y - 1, 20, 26, C.dim); rect(x + 6, y + 1, 16, 22, C.bg); for (int i = 0; i < 3; i++) rect(x + 9, y + 6 + i * 5, 10, 1, C.dim); }
template <class F> static void rows(App& a, F f) {
    int t = top(a.tab), vh = view(a.tab), rh = ROW[a.tab], n = a.count(); float s = a.lists[a.tab].scroll;
    SDL_Rect c = {SIDE, t - 1, 1280 - SIDE, vh + 1}; SDL_RenderSetClipRect(a.r, &c);
    for (int i = (int)(s / rh); i < n && i * rh - s < vh; i++) { float y = t + i * rh - s; rect(X, y + rh - 1, W, 1, C.line); }
    for (int i = (int)(s / rh); i < n && i * rh - s < vh; i++) {
        float y = t + i * rh - s; if (!a.side && i == a.lists[a.tab].sel) cursor(X - 10, y - 1, W + 20, rh + 1);
        f(i, y);
    }
    SDL_RenderSetClipRect(a.r, nullptr);
    if (n * rh > vh) { float h = std::max(30.f, (float)vh * vh / (n * rh)); rect(1256, t + s * (vh - h) / (n * rh - vh), 4, h, C.dim); }
}
static void nothing(const char* s) { text(X + W / 2, 370, 22, C.dim, s, CENTER); }

void App::drawHome() {
    Data& d = *data; uint64_t used = d.sdUsed(); auto v = cats();
    text(X, 122, 24, C.fg, tr(S_SD)); text(X + W, 122, 19, C.dim, fmtSize(used) + " " + tr(S_USED_OF) + " " + fmtSize(d.sdTotal) + ", " + fmtSize(d.sdFree) + " " + tr(S_FREE), RIGHT);
    rect(X, 136, W, 22, C.line); float x = X;
    for (int c : v) { float w = d.sdTotal ? (float)((double)d.cat[c] / d.sdTotal * W) : 0; w = std::min(w, X + W - x); if (w >= 1) rect(x, 136, w, 22, CC[c]); x += w; }
    if (!d.gamesOk || !d.filesOk) text(X, 200, 19, C.warn, tr(!d.gamesOk ? S_WARN_GAMES : S_WARN_FILES), LEFT, W);
    else if (d.nandTotal) {
        uint64_t nu = d.nandTotal > d.nandFree ? d.nandTotal - d.nandFree : 0;
        text(X, 196, 20, C.fg, tr(S_CONSOLE_MEM)); text(X + W, 196, 19, C.dim, fmtSize(nu) + " " + tr(S_USED_OF) + " " + fmtSize(d.nandTotal) + ", " + fmtSize(d.nandFree) + " " + tr(S_FREE), RIGHT);
        rect(X, 208, W, 8, C.line); rect(X, 208, (float)((double)nu / d.nandTotal * W), 8, C.dim);
    }
    rows(*this, [&](int i, float y) {
        int c = v[i]; rect(X + 10, y + 18, 14, 14, CC[c]); text(X + 40, y + 33, 21, C.fg, tr(S_CAT0 + c)); double p = used ? 100.0 * d.cat[c] / used : 0; char b[16]; snprintf(b, sizeof b, p < 1 ? "< 1 %%" : "%.0f %%", p);
        text(X + W - 110, y + 33, 21, C.fg, fmtSize(d.cat[c]), RIGHT); text(X + W - 12, y + 33, 19, C.dim, b, RIGHT);
    });
}
static void tile(SDL_Renderer* r, SDL_Texture* t, float x, float y, int s) { SDL_Rect q = {(int)x, (int)y, s, s}; if (t) SDL_RenderCopy(r, t, nullptr, &q); else rect(x, y, s, s, C.line); }
void App::drawGames() {
    Data& d = *data; if (d.games.empty()) { nothing(tr(d.gamesOk ? S_NO_GAMES : S_ERR_GAMES)); return; }
    rows(*this, [&](int i, float y) {
        Game& g = d.games[i]; char k[24]; snprintf(k, sizeof k, "%llx", (unsigned long long)g.id); tile(r, icon(k, g.icon), X + 8, y + 10, 72);
        text(X + 100, y + 40, 23, C.fg, g.names[g_lang], LEFT, 610); std::string s; uint64_t p[3] = {g.base, g.patch, g.dlc};
        for (int j = 0; j < 3; j++) if (p[j]) s += (s.empty() ? "" : ",  ") + std::string(tr(S_GAME + j)) + " " + fmtSize(p[j]);
        if (g.nand) s += std::string(",  ") + tr(g.sd ? S_SD_AND_CONSOLE : S_CONSOLE_MEM);
        text(X + 100, y + 70, 18, C.dim, s, LEFT, 640); text(X + W - 12, y + 54, 24, C.fg, fmtSize(g.total()), RIGHT);
    });
}
void App::drawSaves() {
    Data& d = *data; if (d.saves.empty()) { nothing(tr(S_NO_SAVES)); return; }
    rows(*this, [&](int i, float y) {
        Save& s = d.saves[i]; char k[24]; snprintf(k, sizeof k, "%llx", (unsigned long long)s.id); const std::vector<uint8_t>* j = &s.icon; for (auto& g : d.games) if (g.id == s.id) j = &g.icon;
        tile(r, icon(k, *j), X + 8, y + 9, 60); text(X + 88, y + 35, 21, C.fg, s.names[g_lang], LEFT, 620);
        text(X + 88, y + 61, 17, C.dim, std::string(tr(s.cache ? S_CACHE : S_SAVE)) + ",  " + tr(s.sd ? S_SD : S_CONSOLE_MEM)); text(X + W - 12, y + 47, 22, C.fg, fmtSize(s.size), RIGHT);
    });
}
void App::drawBrew() {
    auto& h = data->brew; if (h.empty()) { nothing(tr(S_NO_BREW)); return; }
    rows(*this, [&](int i, float y) {
        Brew& b = h[i]; std::string path = joinPath(b.parts).substr(1), n = b.name; if (n == ".overlays") n = tr(S_OVERLAYS); else if (n == ".packages") n = tr(S_PACKAGES);
        if (b.icon.empty()) { if (b.dir) folder(X + 24, y + 27); else sheet(X + 24, y + 27); } else tile(r, icon(path, b.icon), X + 8, y + 9, 60);
        text(X + 88, y + 35, 21, C.fg, n, LEFT, 620); text(X + 88, y + 61, 17, C.dim, path, LEFT, 620); text(X + W - 12, y + 47, 22, C.fg, fmtSize(b.size), RIGHT);
    });
}
void App::drawFiles() {
    std::string p = catList ? tr(S_CAT0 + cat) : tr(S_SD); uint64_t tot = 0; if (!catList) for (auto& q : dir) p += " / " + q;
    const Node* d = catList ? nullptr : nodeAt(data->root, dir); if (d) tot = d->size; else for (auto& f : files) tot += f.n->size;
    text(X, 120, 20, C.dim, p, LEFT, 720); text(X + W - 12, 120, 20, C.dim, fmtSize(tot), RIGHT); rect(X, top(T_FILES) - 2, W, 1, C.line);
    if (files.empty()) { nothing(tr(d && d->unreadable ? S_UNREADABLE : S_EMPTY)); return; }
    rows(*this, [&](int i, float y) {
        const Node& n = *files[i].n; if (n.dir) folder(X + 12, y + 16); else sheet(X + 12, y + 16);
        text(X + 58, y + 36, 21, C.fg, catList ? joinPath(files[i].parts).substr(1) : n.name, LEFT, 660); text(X + W - 12, y + 36, 21, C.fg, fmtSize(n.size), RIGHT);
    });
}
void App::drawSettings() {
    rows(*this, [&](int i, float y) { int c = 0; auto v = choices(i, c); text(X + 12, y + 42, 22, C.fg, tr(SET_STR[i])); text(X + W - 12, y + 42, 21, C.acc, v[c], RIGHT); });
    int y = top(T_SET) + SETTINGS * ROW[T_SET] + 44; text(X + 12, y, 18, C.dim, std::string("NX Storage, ") + tr(S_VERSION) + " " APP_VER);
    if (saveErr) text(X + 12, y + 32, 18, C.warn, tr(S_SAVE_ERR), LEFT, W - 24);
}
void App::drawSide() {
    rect(0, HEAD + 1, SIDE, FOOT - HEAD - 1, C.side);
    for (int i = 0; i < T_COUNT; i++) {
        float y = SY + i * SH; bool on = i == tab; if (on && side) cursor(36, y, SIDE - 60, SH); if (on) rect(46, y + 12, 4, SH - 24, C.acc);
        text(64, y + 39, 22, on ? C.acc : C.fg, tr(TAB_STR[i]), LEFT, SIDE - 96);
    }
}
// Symboles de boutons de la console s'ils existent, sinon un rond avec la lettre.
static int button(float x, const char* g, uint32_t cp, const char* b, bool dry) {
    if (hasGlyph(cp)) { if (!dry) text(x, 692, 26, C.fg, g); return textW(g, 26); }
    if (!dry) { rrect(x, 672, 26, 26, 13, C.fg); text(x + 13, 691, 17, C.bg, b, CENTER); }
    return 26;
}
void App::drawFooter() {
    struct H { int id; const char* g; uint32_t cp; const char* b; int s; }; std::vector<H> h; bool list = data && tab >= T_GAMES && tab <= T_FILES;
    if (data && !next) h.push_back({5, "\uE0E2", 0xE0E2, "X", S_REFRESH});
    if (list && !next && !side && tab != T_SAVES) h.push_back({4, "\uE0F0", 0xE0F0, "-", S_DELETE});
    if (list) h.push_back({3, "\uE0E3", 0xE0E3, "Y", S_SORT});
    h.push_back({6, "\uE0EF", 0xE0EF, "+", S_QUIT});
    if (data && !side) h.push_back({0, "\uE0E1", 0xE0E1, "B", S_BACK});
    if (data && (side || tab != T_SAVES)) h.push_back({1, "\uE0E0", 0xE0E0, "A", tab == T_SET && !side ? S_CHOOSE : S_OPEN});
    foot.clear(); rect(30, FOOT, 1220, 1, C.fg); float x = 1236;
    for (size_t i = h.size(); i-- > 0;) {
        int w = button(0, h[i].g, h[i].cp, h[i].b, true) + 9 + textW(tr(h[i].s), 19); x -= w; int bw = button(x, h[i].g, h[i].cp, h[i].b, false);
        text(x + bw + 9, 691, 19, C.fg, tr(h[i].s)); foot.push_back({(int)x - 12, FOOT, w + 24, 72, h[i].id}); x -= 32;
    }
}
static std::vector<std::string> wrap(const std::string& s, int px, int w) {
    std::vector<std::string> v; std::string cur; size_t i = 0;
    while (i < s.size()) { size_t j = s.find(' ', i); if (j == std::string::npos) j = s.size(); std::string word = s.substr(i, j - i), t = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && textW(t, px) > w) { v.push_back(cur); cur = word; } else cur = t; i = j + 1; }
    if (!cur.empty()) v.push_back(cur);
    return v;
}
void App::drawDlg() {
    dbox.clear(); if (dlg == D_NONE) return;
    const int w = 760, x = (1280 - w) / 2, in = x + 44, iw = w - 88; bool list = dlg == D_PICK || dlg == D_ACT;
    std::vector<std::string> body; if (dlg == D_CONFIRM || dlg == D_MSG) body = wrap(dInfo, 20, iw);
    int nb = list ? (int)opts.size() : 0, hd = dlg == D_ACT ? 116 : 84, h = list ? hd + nb * 62 + 14 : dlg == D_BUSY ? 176 : 136 + (int)body.size() * 30 + 88, y = (720 - h) / 2;
    rect(0, 0, 1280, 720, C.shade); rrect(x, y, w, h, 4, C.bg);
    int head = dlg == D_PICK ? SET_STR[pickRow] : dlg == D_ACT ? S_WHAT : dlg == D_CONFIRM ? S_SURE : dlg == D_BUSY ? S_BUSY : dHead;
    text(in, y + 54, 25, C.fg, tr(head), LEFT, iw);
    if (dlg != D_PICK) { std::string sz = dlg == D_CONFIRM ? fmtSize(dSize) : ""; int sw = sz.empty() ? 0 : textW(sz, 20) + 24; text(in, y + 92, 20, C.dim, dTitle, LEFT, iw - sw); if (sw) text(in + iw, y + 92, 20, C.fg, sz, RIGHT); }
    if (dlg == D_BUSY) { text(in, y + 138, 19, C.warn, tr(S_BUSY2)); return; }
    if (list) {
        int cur = -1; if (dlg == D_PICK) choices(pickRow, cur);
        for (int i = 0; i < nb; i++) rect(in, y + hd + i * 62, iw, 1, C.line);
        for (int i = 0; i < nb; i++) {
            int by = y + hd + i * 62; if (i == dsel) cursor(in - 12, by, iw + 24, 62);
            text(in + 8, by + 39, 21, i == cur ? C.acc : C.fg, opts[i], LEFT, iw - 16); dbox.push_back({in - 12, by, iw + 24, 62, i});
        }
        return;
    }
    for (size_t i = 0; i < body.size(); i++) text(in, y + 136 + i * 30, 20, C.fg, body[i]);
    int by = y + h - 66, n = dlg == D_MSG ? 1 : 2, bw = w / n; rect(x, by, w, 1, C.line); if (n == 2) rect(x + bw, by, 1, 66, C.line);
    for (int i = 0; i < n; i++) { if (i == dsel) cursor(x + i * bw, by, bw, 66); text(x + i * bw + bw / 2, by + 41, 22, C.acc, tr(n == 1 ? S_OK : i ? S_DELETE : S_CANCEL), CENTER); dbox.push_back({x + i * bw, by, bw, 66, i}); }
}
void App::draw() {
    loaded = 0; SDL_SetRenderDrawColor(r, C.bg.r, C.bg.g, C.bg.b, 255); SDL_RenderClear(r); text(64, 52, 27, C.fg, "NX Storage");
    std::string s; if (!data || next) s = prog.phase == 0 ? std::string(tr(S_READ_GAMES)) : std::string(tr(S_READ_FILES)) + " " + std::to_string(prog.files.load());
    if (data) {
        if (next) text(X + W, 51, 19, C.dim, s, RIGHT); else if (tab >= T_GAMES && tab <= T_FILES) text(X + W, 51, 19, C.dim, tr(S_BIG + set.sort), RIGHT);
        drawSide();
        switch (tab) { case T_HOME: drawHome(); break; case T_GAMES: drawGames(); break; case T_SAVES: drawSaves(); break; case T_BREW: drawBrew(); break; case T_FILES: drawFiles(); break; default: drawSettings(); }
    } else { text(640, 350, 25, C.fg, s, CENTER); if (platAppletMode()) text(640, 400, 19, C.warn, tr(S_APPLET), CENTER); }
    rect(30, HEAD, 1220, 1, C.fg); drawFooter(); drawDlg();
}
