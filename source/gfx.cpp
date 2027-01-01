#include "gfx.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <cmath>
#include <unordered_map>
#include <vector>
static SDL_Renderer* R; static FT_Library ft; static std::vector<FT_Face> faces;
struct Glyph { SDL_Texture* t; int w, h, l, top, adv; };
static std::unordered_map<uint64_t, Glyph> cache;

bool gfxInit(SDL_Renderer* r) {
    R = r; if (FT_Init_FreeType(&ft)) return false;
    for (auto& f : platFonts()) { FT_Face a; if (!FT_New_Memory_Face(ft, (const FT_Byte*)f.data, f.size, 0, &a)) faces.push_back(a); }
    return !faces.empty();
}
void gfxExit() {
    for (auto& g : cache) if (g.second.t) SDL_DestroyTexture(g.second.t);
    cache.clear(); for (auto f : faces) FT_Done_Face(f); faces.clear(); if (ft) FT_Done_FreeType(ft); ft = nullptr;
}
bool hasGlyph(uint32_t cp) { for (auto f : faces) if (FT_Get_Char_Index(f, cp)) return true; return false; }
static const Glyph& glyph(uint32_t cp, int px) {
    uint64_t k = (uint64_t)px << 32 | cp; auto it = cache.find(k); if (it != cache.end()) return it->second;
    Glyph g = {}; FT_Face f = faces[0]; FT_UInt gi = 0;
    for (auto q : faces) if ((gi = FT_Get_Char_Index(q, cp))) { f = q; break; }
    FT_Set_Pixel_Sizes(f, 0, px);
    if (!FT_Load_Glyph(f, gi, FT_LOAD_RENDER)) {
        auto* s = f->glyph; auto& b = s->bitmap;
        g.w = b.width; g.h = b.rows; g.l = s->bitmap_left; g.top = s->bitmap_top; g.adv = s->advance.x >> 6;
        if (g.w && g.h && b.pixel_mode == FT_PIXEL_MODE_GRAY) {
            std::vector<uint8_t> px4(g.w * g.h * 4, 255);
            for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) px4[(y * g.w + x) * 4 + 3] = b.buffer[y * b.pitch + x];
            g.t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, g.w, g.h);
            if (g.t) { SDL_UpdateTexture(g.t, nullptr, px4.data(), g.w * 4); SDL_SetTextureBlendMode(g.t, SDL_BLENDMODE_BLEND); }
        }
    }
    return cache[k] = g;
}
// UTF-8 tolérant : un octet invalide devient U+FFFD.
static uint32_t next(const std::string& s, size_t& i) {
    uint8_t c = s[i++]; if (c < 0x80) return c;
    int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : -1; if (n < 0) return 0xFFFD;
    uint32_t v = c & (0x3F >> n);
    while (n--) { if (i >= s.size() || (s[i] & 0xC0) != 0x80) return 0xFFFD; v = v << 6 | (s[i++] & 0x3F); }
    return v;
}
int textW(const std::string& s, int px) { int w = 0; for (size_t i = 0; i < s.size();) w += glyph(next(s, i), px).adv; return w; }
void text(float x, float y, int px, SDL_Color c, const std::string& in, Align a, int maxW) {
    std::string s = in; int w = textW(s, px);
    if (maxW && w > maxW) {
        int lim = maxW - glyph(0x2026, px).adv, cur = 0; size_t i = 0, cut = 0;
        while (i < s.size()) { size_t j = i; cur += glyph(next(s, j), px).adv; if (cur > lim) break; i = cut = j; }
        s = s.substr(0, cut) + "…"; w = textW(s, px);
    }
    if (a == CENTER) x -= w / 2; else if (a == RIGHT) x -= w;
    for (size_t i = 0; i < s.size();) {
        const Glyph& g = glyph(next(s, i), px);
        if (g.t) {
            SDL_SetTextureColorMod(g.t, c.r, c.g, c.b); SDL_SetTextureAlphaMod(g.t, c.a);
            SDL_Rect d = {(int)x + g.l, (int)y - g.top, g.w, g.h}; SDL_RenderCopy(R, g.t, nullptr, &d);
        }
        x += g.adv;
    }
}
void rect(float x, float y, float w, float h, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(R, c.r, c.g, c.b, c.a);
    SDL_FRect r = {x, y, w, h}; SDL_RenderFillRectF(R, &r);
}
void rrect(float x, float y, float w, float h, float rad, SDL_Color c) {
    rad = std::fmin(rad, std::fmin(w, h) / 2); int n = (int)rad;
    rect(x, y + n, w, h - 2 * n, c);
    for (int i = 0; i < n; i++) {
        float d = rad - i - 0.5f, in = rad - std::sqrt(rad * rad - d * d);
        rect(x + in, y + i, w - 2 * in, 1, c); rect(x + in, y + h - 1 - i, w - 2 * in, 1, c);
    }
}
