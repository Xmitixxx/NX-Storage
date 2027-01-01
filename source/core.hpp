// Logique commune (sans dépendance Switch) : arbre de fichiers, catégories.
#pragma once
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>
#include "i18n.hpp"

struct Node {
    std::string name;
    uint64_t size = 0;
    bool dir = false;
    bool unreadable = false;
    std::vector<Node> children;
    const Node* find(const char* n) const;
};

struct Game {
    uint64_t id = 0;
    std::string names[L_COUNT];           // un nom par langue
    uint64_t base = 0, patch = 0, dlc = 0;
    uint64_t sd = 0, nand = 0;            // répartition par emplacement
    std::vector<uint8_t> icon;            // JPEG
    uint64_t total() const { return base + patch + dlc; }
};

struct Save { uint64_t id = 0; std::string names[L_COUNT]; uint64_t size = 0; bool sd = false, cache = false; std::vector<uint8_t> icon; };
struct Brew { std::vector<std::string> parts; std::string name; uint64_t size = 0; bool dir = false; std::vector<uint8_t> icon; std::string nro; };   // nro : chemin à lancer, vide s'il n'y en a pas

enum Cat { C_GAMES, C_PATCH, C_DLC, C_OTHERNX, C_SAVES, C_ALBUM, C_HOMEBREW, C_SYSTEM, C_FILES, C_UNKNOWN, C_COUNT };

struct CatItem { int cat; std::vector<std::string> parts; uint64_t size; };   // élément de la SD rattaché à une catégorie

struct Data {
    Node root;                            // carte SD
    std::vector<Game> games;
    std::vector<Save> saves;
    std::vector<Brew> brew;
    std::vector<CatItem> items;
    uint64_t sdTotal = 0, sdFree = 0, nandTotal = 0, nandFree = 0;
    uint64_t sdBase = 0, sdPatch = 0, sdDlc = 0;
    uint64_t cat[C_COUNT] = {};
    bool gamesOk = true, filesOk = true;
    uint64_t sdUsed() const { return sdTotal > sdFree ? sdTotal - sdFree : 0; }
};

struct Progress {
    std::atomic<uint32_t> files{0};
    std::atomic<uint64_t> bytes{0};
    std::atomic<int> phase{0};            // 0 jeux, 1 fichiers
    std::atomic<bool> stop{false};
};

struct Entry { std::string name; bool dir; uint64_t size; };

enum Sort { SORT_BIG, SORT_SMALL, SORT_NAME, SORT_COUNT };
void sortData(Data& d, int mode);           // déplace les Node : ne pas garder de pointeur vers l'arbre
uint32_t countFiles(const Node& n);
// Chemin (composants depuis la racine SD) à ne jamais supprimer ? self = chemin de l'appli elle-même.
bool isProtected(const std::vector<std::string>& parts, const std::string& self);
std::string joinPath(const std::vector<std::string>& parts);

enum Act { ACT_GAME, ACT_PATH };
enum : uint32_t { ERR_RUNNING = 0xF0000001, ERR_NOTHING, ERR_PROTECTED, ERR_NRO, ERR_LOADER };   // refus de l'appli ; le reste vient de la console
struct Target { Act act = ACT_PATH; uint64_t id = 0; std::vector<std::string> parts; bool dir = false; };
// Fournies par la plateforme.
uint32_t platDelete(const Target& t);      // 0 = réussi ; seul point d'effacement de l'appli
std::string platSelf();
uint32_t platLaunchNro(const std::string& path);   // prépare le .nro, qui démarre quand l'appli se ferme
uint32_t platLaunchGame(uint64_t id);              // la console ferme l'appli et ouvre le jeu
bool validNro(const std::string& path);
bool platListDir(const std::string& path, std::vector<Entry>& out);
void platLoadGames(Data& d, Progress& p);
void platSpace(Data& d);
void platLoadSaves(Data& d, Progress& p);
bool platRead(const std::string& path, uint64_t off, void* buf, size_t n);

void scanTree(Node& root, Progress& p);
void categorize(Data& d);
void listBrew(Data& d, Progress& p);
const Node* nodeAt(const Node& root, const std::vector<std::string>& parts);
bool before(uint64_t sa, const std::string& na, uint64_t sb, const std::string& nb, int mode);
void scanAll(Data& d, Progress& p);
std::string fmtSize(uint64_t b);
bool isNro(const std::string& n);
