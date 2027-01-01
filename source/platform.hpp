#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
struct Input { bool up=0,down=0,left=0,right=0,a=0,b=0,x=0,y=0,l=0,r=0,plus=0,minus=0; bool touch=false; int tx=0,ty=0; };
struct FontData { const void* data; size_t size; };
bool platInit(const char* argv0);
void platBusy(bool on);      // retarde la fermeture et la mise en veille pendant un effacement
void platExit();
bool platRunning();          // faux = quitter
void platInput(Input& in);   // boutons : front montant + répétition pour les directions
std::vector<FontData> platFonts();
bool platAppletMode();
bool platDark();                      // thème choisi dans la console
int platSystemLang();             // valeur de Lang
const char* platConfigDir();

