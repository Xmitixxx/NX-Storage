#include "core.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <strings.h>

static_assert((int)S_CAT9 - (int)S_CAT0 + 1 == C_COUNT);

const Node* Node::find(const char* n) const {
    for (auto& c : children) if (!strcasecmp(c.name.c_str(), n)) return &c;   // FAT : casse ignorée
    return nullptr;
}

bool isNro(const std::string& n) { return n.size() > 4 && !strcasecmp(n.c_str() + n.size() - 4, ".nro"); }

std::string fmtSize(uint64_t b) {
    static const char* fr[] = {"o", "Ko", "Mo", "Go", "To"}; static const char* en[] = {"B", "KB", "MB", "GB", "TB"};
    const char** u = g_lang == L_FR ? fr : en;
    double v = (double)b; int i = 0;
    while (v >= 1024 && i < 4) { v /= 1024; i++; }
    char t[32]; snprintf(t, sizeof t, (i == 0 || v >= 100) ? "%.0f %s" : "%.1f %s", v, u[i]);
    if (g_lang != L_EN) for (char* c = t; *c; c++) if (*c == '.') *c = ',';
    return t;
}

static void scanDir(Node& n, const std::string& path, Progress& p, int depth) {
    if (p.stop || depth > 48) return;
    std::vector<Entry> es;
    if (!platListDir(path.empty() ? "/" : path, es)) n.unreadable = true;
    n.children.reserve(es.size());
    for (auto& e : es) {
        Node c; c.name = std::move(e.name); c.dir = e.dir; c.size = e.dir ? 0 : e.size;
        if (!c.dir) { p.files++; p.bytes += c.size; }
        n.children.push_back(std::move(c));
    }
    std::vector<Entry>().swap(es);
    for (auto& c : n.children) {
        if (c.dir) scanDir(c, path + "/" + c.name, p, depth + 1);
        n.size += c.size;
    }
}

void scanTree(Node& root, Progress& p) { root = Node(); root.dir = true; scanDir(root, "", p, 0); }

const Node* nodeAt(const Node& root, const std::vector<std::string>& parts) {
    const Node* n = &root; for (auto& p : parts) if (!(n = n->find(p.c_str()))) return nullptr;
    return n;
}

// Range chaque élément de la carte dans une catégorie. Les totaux et l'écran « contenu d'une catégorie » viennent d'ici.
void categorize(Data& d) {
    d.items.clear(); for (auto& c : d.cat) c = 0;
    auto add = [&](int cat, std::vector<std::string> parts, uint64_t size) { d.cat[cat] += size; d.items.push_back({cat, std::move(parts), size}); };
    auto nintendo = [&](const Node& n, const std::vector<std::string>& at) {
        for (auto& c : n.children) { auto p = at; p.push_back(c.name); add(!strcasecmp(c.name.c_str(), "save") ? C_SAVES : !strcasecmp(c.name.c_str(), "Album") ? C_ALBUM : C_OTHERNX, p, c.size); }
    };
    static const char* sys[] = {"atmosphere", "bootloader", "config", "SaltySD", "sept", "emuiibo", "warmboot_mariko", "backup",
        "exosphere.ini", "boot.dat", "boot.ini", "payload.bin", "hbmenu.nro", "System Volume Information"};
    for (auto& c : d.root.children) {
        const char* n = c.name.c_str();
        if (c.dir && !strcasecmp(n, "Nintendo")) { nintendo(c, {c.name}); continue; }
        if (c.dir && !strcasecmp(n, "emuMMC")) {
            for (auto& e : c.children) {
                const Node* q = e.dir ? e.find("Nintendo") : nullptr;
                if (!q) { add(C_SYSTEM, {c.name, e.name}, e.size); continue; }
                for (auto& f : e.children) if (&f == q) nintendo(f, {c.name, e.name, f.name}); else add(C_SYSTEM, {c.name, e.name, f.name}, f.size);
            }
            continue;
        }
        bool s = false; for (auto* k : sys) if (!strcasecmp(n, k)) s = true;
        add(s ? C_SYSTEM : (c.dir && !strcasecmp(n, "switch")) || (!c.dir && isNro(c.name)) ? C_HOMEBREW : C_FILES, {c.name}, c.size);
    }
    d.cat[C_GAMES] = d.sdBase; d.cat[C_PATCH] = d.sdPatch; d.cat[C_DLC] = d.sdDlc;
    uint64_t known = d.sdBase + d.sdPatch + d.sdDlc;
    d.cat[C_OTHERNX] = d.cat[C_OTHERNX] > known ? d.cat[C_OTHERNX] - known : 0;
    uint64_t sum = 0; for (int i = 0; i < C_UNKNOWN; i++) sum += d.cat[i];
    d.cat[C_UNKNOWN] = d.sdUsed() > sum ? d.sdUsed() - sum : 0;
}

// Nom et icône lus à la fin du .nro (section ASET), comme le fait le menu homebrew.
bool validNro(const std::string& path) { uint8_t h[0x1C]; return platRead(path, 0, h, sizeof h) && !memcmp(h + 0x10, "NRO0", 4); }
static void readNro(const std::string& path, Brew& b) {
    auto u32at = [](const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }; auto u64at = [](const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; };
    uint8_t h[0x1C], a[0x38];
    if (!platRead(path, 0, h, sizeof h) || memcmp(h + 0x10, "NRO0", 4)) return;
    uint64_t at = u32at(h + 0x18); if (!platRead(path, at, a, sizeof a) || memcmp(a, "ASET", 4)) return;
    uint64_t io = u64at(a + 8), is = u64at(a + 16), no = u64at(a + 24), ns = u64at(a + 32); const uint64_t big = 1ull << 32;
    if (is > 0 && is <= 512 * 1024 && io < big) { b.icon.resize(is); if (!platRead(path, at + io, b.icon.data(), is)) b.icon.clear(); }
    if (ns >= 0x3000 && no < big) {
        std::vector<char> n(0x3000); if (!platRead(path, at + no, n.data(), n.size())) return;
        for (int i = 0; i < 16; i++) if (size_t l = strnlen(&n[i * 0x300], 0x200)) { b.name.assign(&n[i * 0x300], l); break; }
    }
}
void listBrew(Data& d, Progress& p) {
    d.brew.clear();
    auto add = [&](const Node& n, std::vector<std::string> parts) {
        if (p.stop || n.name.rfind("._", 0) == 0 || (!n.dir && !isNro(n.name))) return;      // « ._x » : restes de macOS
        Brew b; b.parts = std::move(parts); b.size = n.size; b.dir = n.dir; b.name = n.dir ? n.name : n.name.substr(0, n.name.size() - 4);
        const Node* best = n.dir ? nullptr : &n;
        for (auto& c : n.children) if (!c.dir && isNro(c.name) && c.name.rfind("._", 0) != 0) {
            if (!strcasecmp(c.name.substr(0, c.name.size() - 4).c_str(), n.name.c_str())) { best = &c; break; }
            if (!best || c.size > best->size) best = &c;
        }
        if (best) { b.nro = joinPath(b.parts) + (n.dir ? "/" + best->name : ""); readNro(b.nro, b); }
        d.brew.push_back(std::move(b));
    };
    for (auto& c : d.root.children) {
        if (c.dir && !strcasecmp(c.name.c_str(), "switch")) { for (auto& h : c.children) add(h, {c.name, h.name}); }
        else if (!c.dir && strcasecmp(c.name.c_str(), "hbmenu.nro")) add(c, {c.name});
    }
}

void scanAll(Data& d, Progress& p) {
    platSpace(d);
    p.phase = 0; platLoadGames(d, p); if (p.stop) return;
    platLoadSaves(d, p); if (p.stop) return;
    p.phase = 1; scanTree(d.root, p);
    d.filesOk = !d.root.unreadable;
    if (!p.stop) { categorize(d); listBrew(d, p); }
}

bool before(uint64_t sa, const std::string& na, uint64_t sb, const std::string& nb, int mode) {
    if (mode != SORT_NAME && sa != sb) return mode == SORT_BIG ? sa > sb : sa < sb;
    int c = strcasecmp(na.c_str(), nb.c_str()); return c ? c < 0 : na < nb;
}
static void sortTree(Node& n, int mode) {
    std::sort(n.children.begin(), n.children.end(), [&](const Node& a, const Node& b) { return before(a.size, a.name, b.size, b.name, mode); });
    for (auto& c : n.children) if (c.dir) sortTree(c, mode);
}
void sortData(Data& d, int mode) {
    sortTree(d.root, mode);
    std::sort(d.games.begin(), d.games.end(), [&](const Game& a, const Game& b) { return before(a.total(), a.names[g_lang], b.total(), b.names[g_lang], mode); });
    std::sort(d.saves.begin(), d.saves.end(), [&](const Save& a, const Save& b) { return before(a.size, a.names[g_lang], b.size, b.names[g_lang], mode); });
    std::sort(d.brew.begin(), d.brew.end(), [&](const Brew& a, const Brew& b) { return before(a.size, a.name, b.size, b.name, mode); });
}
uint32_t countFiles(const Node& n) { if (!n.dir) return 1; uint32_t t = 0; for (auto& c : n.children) t += countFiles(c); return t; }
std::string joinPath(const std::vector<std::string>& p) { std::string s; for (auto& c : p) s += "/" + c; return s; }

static std::string low(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
bool isProtected(const std::vector<std::string>& in, const std::string& self) {
    if (in.empty()) return true;
    std::vector<std::string> p;
    for (auto& c : in) { if (c.empty() || c == "." || c == ".." || c.find_first_of("/\\:") != std::string::npos) return true; p.push_back(low(c)); }
    auto in_ = [](const std::string& s, std::initializer_list<const char*> l) { for (auto* k : l) if (s == k) return true; return false; };
    // L'appli elle-même, ou un dossier qui la contient.
    std::string path = low(joinPath(in)), me = low(self);
    if (!me.empty() && (me == path || me.compare(0, path.size() + 1, path + "/") == 0)) return true;
    // Jeux, sauvegardes, système et démarrage : jamais, à aucune profondeur.
    if (in_(p[0], {"nintendo", "emummc", "bootloader", "sept", "warmboot_mariko", "system volume information"})) return true;
    if (p[0] == "atmosphere") return !(p.size() >= 3 && in_(p[1], {"crash_reports", "erpt_reports", "fatal_reports", "fatal_errors", "logs"}));
    if (p[0] == "config") return p.size() == 1;
    if (p[0] == "switch") return p.size() == 1 || (p.size() == 2 && in_(p[1], {".overlays", ".packages"}));
    if (p.size() == 1 && (in_(p[0], {"exosphere.ini", "boot.dat", "boot.ini", "payload.bin", "hbmenu.nro", "reboot_payload.bin", "prod.keys", "title.keys"}) || p[0].rfind("hekate", 0) == 0)) return true;
    return false;
}
