#pragma once
#include <cstdint>
#include <vector>
// Somme des fichiers (NCA) d'un titre, lus page par page.
// list(buf, max, debut, &lus) -> bool ; sizeOf(info) -> octets, 0 si le fichier n'est pas installé.
template <class Info, class List, class Size>
bool sumContents(uint64_t& total, List list, Size sizeOf) {
    std::vector<Info> buf(64); total = 0;
    for (int32_t start = 0;;) {
        int32_t n = 0;
        if (!list(buf.data(), (int32_t)buf.size(), start, &n)) return false;
        for (int32_t i = 0; i < n; i++) total += sizeOf(buf[i]);
        if (n < (int32_t)buf.size()) return true;
        start += n;
    }
}
