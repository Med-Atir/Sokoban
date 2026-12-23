#ifndef UI_HUD_H
#define UI_HUD_H

#include <SDL3/SDL.h>
#include <SDL3/SDL_ttf.h>
#include "core/game.h"
#include "ui/assets.h"

typedef struct {
    TTF_Font *font;
    SDL_Texture *level_texture;
    SDL_Texture *moves_texture;   
    SDL_Texture *timer_texture;   
    SDL_Texture *quotas_texture;  
    int level;
    int steps;
    int pushes;
    int seconds;
    int undo_remaining;
    int hint_remaining;
} HUD;

int  ui_hud_init(HUD *hud, TTF_Font *font);
void ui_hud_update(const HUD *hud, SDL_Renderer *renderer, const Game_State *state);
void ui_hud_render(HUD *hud, SDL_Renderer *renderer);
void ui_hud_destroy(HUD *hud);

#endif /* UI_HUD_H */
