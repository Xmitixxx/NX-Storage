// Accès Switch. Écritures : platDelete (toujours après confirmation) et les réglages (i18n.cpp).
#include <switch.h>
#include <zlib.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include "core.hpp"
#include "platform.hpp"
#include "sizes.hpp"

static PadState g_pad;
static bool g_ns, g_ncm, g_pl;

static std::string g_self;
std::string platSelf() { return g_self; }
void platBusy(bool on) { if (on) appletLockExit(); else appletUnlockExit(); appletSetAutoSleepDisabled(on); }

bool platInit(const char* argv0) {
    if (argv0) { g_self = argv0; size_t c = g_self.find(':'); if (c != std::string::npos) g_self = g_self.substr(c + 1); }
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&g_pad);
    hidInitializeTouchScreen();
    g_ns = R_SUCCEEDED(nsInitialize());
    g_ncm = R_SUCCEEDED(ncmInitialize());
    g_pl = R_SUCCEEDED(plInitialize(PlServiceType_User));
    return g_pl;
}
void platExit() { if (g_pl) plExit(); if (g_ncm) ncmExit(); if (g_ns) nsExit(); }
const char* platConfigDir() { return "sdmc:/config/nx-storage"; }
int platSystemLang() {
    u64 code = 0; SetLanguage l = SetLanguage_ENUS;
    if (R_SUCCEEDED(setInitialize())) { if (R_FAILED(setGetSystemLanguage(&code)) || R_FAILED(setMakeLanguage(code, &l))) l = SetLanguage_ENUS; setExit(); }
    switch (l) { case SetLanguage_FR: case SetLanguage_FRCA: return L_FR; case SetLanguage_ES: case SetLanguage_ES419: return L_ES; case SetLanguage_DE: return L_DE; default: return L_EN; }
}
bool platDark() { ColorSetId c = ColorSetId_Dark; if (R_SUCCEEDED(setsysInitialize())) { if (R_FAILED(setsysGetColorSetId(&c))) c = ColorSetId_Dark; setsysExit(); } return c == ColorSetId_Dark; }
bool platRunning() { return appletMainLoop(); }
bool platAppletMode() { AppletType t = appletGetAppletType(); return t != AppletType_Application && t != AppletType_SystemApplication; }

void platInput(Input& in) {
    in = Input();
    padUpdate(&g_pad);
    u64 dn = padGetButtonsDown(&g_pad), held = padGetButtons(&g_pad);
    const u64 dirs[4] = {HidNpadButton_AnyUp, HidNpadButton_AnyDown, HidNpadButton_AnyLeft, HidNpadButton_AnyRight};
    static u64 since[4], last[4];
    bool* out[4] = {&in.up, &in.down, &in.left, &in.right};
    u64 now = armTicksToNs(armGetSystemTick()) / 1000000;
    for (int i = 0; i < 4; i++) {
        if (!(held & dirs[i])) { since[i] = 0; continue; }
        if (!since[i]) { since[i] = last[i] = now; *out[i] = true; }
        else if (now - since[i] > 350 && now - last[i] > 60) { last[i] = now; *out[i] = true; }
    }
    in.a = dn & HidNpadButton_A; in.b = dn & HidNpadButton_B; in.x = dn & HidNpadButton_X;
    in.y = dn & HidNpadButton_Y; in.minus = dn & HidNpadButton_Minus;
    in.l = dn & (HidNpadButton_L | HidNpadButton_ZL); in.r = dn & (HidNpadButton_R | HidNpadButton_ZR);
    in.plus = dn & HidNpadButton_Plus;
    HidTouchScreenState ts = {};
    if (hidGetTouchScreenStates(&ts, 1) && ts.count > 0) { in.touch = true; in.tx = ts.touches[0].x; in.ty = ts.touches[0].y; }
}

std::vector<FontData> platFonts() {
    std::vector<FontData> v;
    const PlSharedFontType t[] = {PlSharedFontType_Standard, PlSharedFontType_ChineseSimplified, PlSharedFontType_ExtChineseSimplified,
                                  PlSharedFontType_ChineseTraditional, PlSharedFontType_KO, PlSharedFontType_NintendoExt};
    for (auto k : t) { PlFontData f; if (R_SUCCEEDED(plGetSharedFontByType(&f, k))) v.push_back({f.address, f.size}); }
    return v;
}

bool platListDir(const std::string& path, std::vector<Entry>& out) {
    FsFileSystem* fs = fsdevGetDeviceFileSystem("sdmc");
    if (!fs || path.size() >= FS_MAX_PATH) return false;
    char p[FS_MAX_PATH] = {}; memcpy(p, path.c_str(), path.size());
    FsDir d;
    if (R_FAILED(fsFsOpenDirectory(fs, p, FsDirOpenMode_ReadDirs | FsDirOpenMode_ReadFiles, &d))) return false;
    const size_t N = 64;
    std::vector<FsDirectoryEntry> buf(N);
    bool ok = true;
    for (;;) {
        s64 n = 0;
        if (R_FAILED(fsDirRead(&d, &n, N, buf.data()))) { ok = false; break; }
        if (n <= 0) break;
        for (s64 i = 0; i < n; i++) out.push_back({buf[i].name, buf[i].type == FsDirEntryType_Dir, (u64)buf[i].file_size});
    }
    fsDirClose(&d);
    return ok;
}

void platSpace(Data& d) {
    s64 v = 0;
    FsFileSystem* fs = fsdevGetDeviceFileSystem("sdmc");
    if (fs) {
        if (R_SUCCEEDED(fsFsGetTotalSpace(fs, "/", &v))) d.sdTotal = v;
        if (R_SUCCEEDED(fsFsGetFreeSpace(fs, "/", &v))) d.sdFree = v;
    }
    if (g_ns) {
        if (R_SUCCEEDED(nsGetTotalSpaceSize(NcmStorageId_BuiltInUser, &v))) d.nandTotal = v;
        if (R_SUCCEEDED(nsGetFreeSpaceSize(NcmStorageId_BuiltInUser, &v))) d.nandFree = v;
    }
}

// Langue voulue et sa variante régionale, anglais (US, GB), puis la première remplie.
static std::string pickName(const NacpLanguageEntry* l, int n, int lang) {
    static const int pref[L_COUNT][4] = {{3, 9, 0, 1}, {0, 1, 0, 1}, {6, 5, 0, 1}, {4, 4, 0, 1}};
    for (int i : pref[lang]) if (l[i].name[0]) return std::string(l[i].name, strnlen(l[i].name, sizeof l[i].name));
    for (int i = 0; i < n; i++) if (l[i].name[0]) return std::string(l[i].name, strnlen(l[i].name, sizeof l[i].name));
    return "";
}

static void nacpNames(const NacpStruct& n, std::string* out) {
    auto all = [&](const NacpLanguageEntry* l, int c) { for (int k = 0; k < L_COUNT; k++) out[k] = pickName(l, c, k); };
    // Firmwares récents : la table des titres peut être compressée (u16 taille + deflate brut).
    const u8* raw = (const u8*)&n; u16 sz = raw[0] | raw[1] << 8;
    if (sz && sz <= sizeof(n.lang) - 2) {
        std::vector<u8> o(sizeof(NacpLanguageEntry) * 32);
        z_stream z = {}; z.next_in = (Bytef*)raw + 2; z.avail_in = sz; z.next_out = o.data(); z.avail_out = o.size();
        if (inflateInit2(&z, -15) == Z_OK) {
            int r = inflate(&z, Z_FINISH); size_t got = z.total_out; inflateEnd(&z);
            if (r == Z_STREAM_END && got >= sizeof(n.lang)) { all((const NacpLanguageEntry*)o.data(), got / sizeof(NacpLanguageEntry)); return; }
        }
    }
    all(n.lang, 16);
}

static void loadControl(u64 id, std::string* names, std::vector<u8>& icon) {
    auto* cd = (NsApplicationControlData*)calloc(1, sizeof(NsApplicationControlData)); u64 sz = 0;
    if (g_ns && cd && R_SUCCEEDED(nsGetApplicationControlData(NsApplicationControlSource_Storage, id, cd, sizeof *cd, &sz)) && sz >= sizeof(NacpStruct)) {
        nacpNames(cd->nacp, names); size_t is = std::min<size_t>(sz - sizeof(NacpStruct), sizeof cd->icon); icon.assign(cd->icon, cd->icon + is);
    }
    free(cd);
    if (names[0].empty()) { char t[40]; snprintf(t, sizeof t, "%016lX", id); for (int i = 0; i < L_COUNT; i++) names[i] = t; }
}

void platLoadGames(Data& d, Progress& p) {
    d.gamesOk = g_ncm;
    if (!g_ncm) return;
    std::map<u64, Game> m;
    const NcmStorageId st[] = {NcmStorageId_SdCard, NcmStorageId_BuiltInUser};
    for (auto s : st) {
        NcmContentMetaDatabase db;
        if (R_FAILED(ncmOpenContentMetaDatabase(&db, s))) { if (s == NcmStorageId_SdCard) d.gamesOk = false; continue; }
        NcmContentStorage cs; bool csOk = R_SUCCEEDED(ncmOpenContentStorage(&cs, s));
        s32 total = 0, got = 0;
        std::vector<NcmApplicationContentMetaKey> keys(256);
        Result rc = ncmContentMetaDatabaseListApplication(&db, &total, &got, keys.data(), keys.size(), NcmContentMetaType_Unknown);
        if (R_SUCCEEDED(rc) && total > (s32)keys.size()) {
            keys.resize(total);
            rc = ncmContentMetaDatabaseListApplication(&db, &total, &got, keys.data(), keys.size(), NcmContentMetaType_Unknown);
        }
        if (R_FAILED(rc)) { d.gamesOk = false; got = 0; }
        for (s32 i = 0; i < got && !p.stop; i++) {
            u64 sz = 0;
            // ncmContentMetaDatabaseGetSize donne la taille de la fiche, pas celle des fichiers.
            bool ok = sumContents<NcmContentInfo>(sz,
                [&](NcmContentInfo* b, s32 max, s32 start, s32* n) { return R_SUCCEEDED(ncmContentMetaDatabaseListContentInfo(&db, n, b, max, &keys[i].key, start)); },
                [&](const NcmContentInfo& c) -> u64 {
                    bool has = false;
                    if (!csOk || R_FAILED(ncmContentStorageHas(&cs, &has, &c.content_id))) has = c.content_type != NcmContentType_DeltaFragment;
                    u64 v = 0; if (has) ncmContentInfoSizeToU64(&c, &v);
                    return v;
                });
            if (!ok) d.gamesOk = false;
            Game& g = m[keys[i].application_id]; g.id = keys[i].application_id;
            bool sd = s == NcmStorageId_SdCard; (sd ? g.sd : g.nand) += sz;
            switch (keys[i].key.type) {
                case NcmContentMetaType_Application: g.base += sz; if (sd) d.sdBase += sz; break;
                case NcmContentMetaType_Patch: g.patch += sz; if (sd) d.sdPatch += sz; break;
                default: g.dlc += sz; if (sd) d.sdDlc += sz; break;
            }
        }
        if (csOk) ncmContentStorageClose(&cs);
        ncmContentMetaDatabaseClose(&db);
    }
    for (auto& [id, g] : m) {
        if (p.stop) break;
        loadControl(id, g.names, g.icon); p.files++;
        d.games.push_back(std::move(g));
    }
}

// Sauvegardes et caches par jeu. On lit seulement la liste, jamais le contenu.
void platLoadSaves(Data& d, Progress& p) {
    std::map<std::pair<u64, int>, Save> m;
    for (auto sp : {FsSaveDataSpaceId_User, FsSaveDataSpaceId_SdUser}) {
        FsSaveDataInfoReader r; if (R_FAILED(fsOpenSaveDataInfoReader(&r, sp))) continue;
        std::vector<FsSaveDataInfo> b(64); s64 n = 0;
        while (!p.stop && R_SUCCEEDED(fsSaveDataInfoReaderRead(&r, b.data(), b.size(), &n)) && n > 0)
            for (s64 i = 0; i < n; i++) {
                int t = b[i].save_data_type; if (!b[i].application_id || (t != FsSaveDataType_Account && t != FsSaveDataType_Device && t != FsSaveDataType_Cache && t != FsSaveDataType_Bcat)) continue;
                bool sd = sp == FsSaveDataSpaceId_SdUser, cache = t == FsSaveDataType_Cache || t == FsSaveDataType_Bcat;
                Save& s = m[{b[i].application_id, sd * 2 + cache}]; s.id = b[i].application_id; s.sd = sd; s.cache = cache; s.size += b[i].size;
            }
        fsSaveDataInfoReaderClose(&r);
    }
    for (auto& [k, s] : m) {
        if (p.stop) break;
        const Game* g = nullptr; for (auto& x : d.games) if (x.id == s.id) g = &x;
        if (g) for (int i = 0; i < L_COUNT; i++) s.names[i] = g->names[i]; else loadControl(s.id, s.names, s.icon);
        d.saves.push_back(std::move(s));
    }
}

bool platRead(const std::string& path, u64 off, void* buf, size_t n) {
    FsFileSystem* fs = fsdevGetDeviceFileSystem("sdmc"); if (!fs || path.size() >= FS_MAX_PATH) return false;
    char p[FS_MAX_PATH] = {}; memcpy(p, path.c_str(), path.size()); FsFile f;
    if (R_FAILED(fsFsOpenFile(fs, p, FsOpenMode_Read, &f))) return false;
    u64 got = 0; Result rc = fsFileRead(&f, off, buf, n, FsReadOption_None, &got); fsFileClose(&f); return R_SUCCEEDED(rc) && got == n;
}

// ---- Suppression ----
static bool sameApp(u64 a, u64 b) { return (a & ~0xFFFULL) == (b & ~0xFFFULL); }

// Le jeu sert-il en ce moment (lancé, en pause, ou hôte du menu homebrew) ?
static bool inUse(u64 id) {
    u64 me = 0;
    if (R_SUCCEEDED(svcGetInfo(&me, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0)) && sameApp(me, id)) return true;
    bool any = false;
    if (R_SUCCEEDED(nsIsAnyApplicationRunning(&any)) && !any) return false;
    bool known = false; u64 pid = 0, run = 0;
    if (R_SUCCEEDED(pmdmntInitialize())) {
        if (R_SUCCEEDED(pmdmntGetApplicationProcessId(&pid)) && R_SUCCEEDED(pminfoInitialize())) { known = R_SUCCEEDED(pminfoGetProgramId(&run, pid)); pminfoExit(); }
        pmdmntExit();
    }
    return known ? sameApp(run, id) : platAppletMode();   // doute en mode applet : on refuse
}

u32 platDelete(const Target& t) {
    if (t.act == ACT_PATH) {
        if (isProtected(t.parts, g_self)) return ERR_PROTECTED;
        std::string path = joinPath(t.parts); FsFileSystem* fs = fsdevGetDeviceFileSystem("sdmc");
        if (!fs || path.size() >= FS_MAX_PATH) return MAKERESULT(Module_Libnx, LibnxError_BadInput);
        char p[FS_MAX_PATH] = {}; memcpy(p, path.c_str(), path.size());
        return t.dir ? fsFsDeleteDirectoryRecursively(fs, p) : fsFsDeleteFile(fs, p);
    }
    if (!t.id) return ERR_NOTHING;
    if (inUse(t.id)) return ERR_RUNNING;
    return g_ns ? nsDeleteApplicationCompletely(t.id) : MAKERESULT(Module_Libnx, LibnxError_NotInitialized);   // jeu + mises à jour + DLC, comme le menu de la console
}

// ---- Lancement ----
u32 platLaunchNro(const std::string& path) {
    std::string p = "sdmc:" + path, arg = "\"" + p + "\"";
    if (!envHasNextLoad()) return ERR_LOADER;
    if (p.size() >= 512 || !validNro(path)) return ERR_NRO;      // 512 : limite du chargeur, qui ne la vérifie pas
    return envSetNextLoad(p.c_str(), arg.c_str());
}
u32 platLaunchGame(u64 id) { return appletRequestLaunchApplication(id, nullptr); }
