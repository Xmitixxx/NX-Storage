#include <SDL.h>
#include <SDL_image.h>
#include "app.hpp"
#include "gfx.hpp"
int main(int argc, char** argv) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    SDL_Window* w = SDL_CreateWindow("NX Storage", 0, 0, 1280, 720, SDL_WINDOW_SHOWN);
    SDL_Renderer* r = w ? SDL_CreateRenderer(w, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : nullptr;
    if (r) {
        SDL_RenderSetLogicalSize(r, 1280, 720); SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
        IMG_Init(IMG_INIT_JPG);
        if (platInit(argc > 0 ? argv[0] : nullptr) && gfxInit(r)) {
            App a; a.r = r; a.set = loadSettings(); applyLang(a.set.lang); a.applyTheme(); a.tab = a.set.start; a.startScan();
            while (platRunning() && !a.quit) {
                SDL_Event e; while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) a.quit = true;
                Input in; platInput(in); a.update(in); a.draw(); SDL_RenderPresent(r);
            }
            a.stop();                     // attend la fin d'un effacement en cours
            if (a.dlg == App::D_BUSY) platBusy(false);
            a.dropIcons();
        }
        gfxExit(); platExit(); IMG_Quit(); SDL_DestroyRenderer(r);
    }
    if (w) SDL_DestroyWindow(w);
    SDL_Quit(); return 0;
}
