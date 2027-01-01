#pragma once
#include <SDL.h>
#include <string>
#include "platform.hpp"
bool gfxInit(SDL_Renderer* r);
void gfxExit();
void rect(float x, float y, float w, float h, SDL_Color c);
void rrect(float x, float y, float w, float h, float rad, SDL_Color c);
enum Align { LEFT, CENTER, RIGHT };
bool hasGlyph(uint32_t cp);
int textW(const std::string& s, int px);
// Dessine sur la ligne de base y ; tronque avec … au-delà de maxW (0 = sans limite).
void text(float x, float y, int px, SDL_Color c, const std::string& s, Align a = LEFT, int maxW = 0);
