#include "ui/ui_hud.h"
#include <stdio.h>
int ui_hud_init(HUD *hud, TTF_Font *font) {
    if (!hud || !font ) return 0;

    hud->font = font;
    hud->level_texture  = NULL;
    hud->moves_texture  = NULL;
    hud->timer_texture  = NULL;
    hud->quotas_texture = NULL;

    hud->level          = 0;
    hud->steps          = 0;
    hud->pushes         = 0;
    hud->seconds        = 0;
    hud->undo_remaining = 0;
    hud->hint_remaining = 0;

    return 1;
}
void ui_hud_update(HUD *hud, SDL_Renderer *renderer, const GameState *state){
    SDL_Color blanc = {255, 255, 255, 255};
    char buffer[64];
    if (!hud || !renderer  || !state) return 0;
    if (hud->level != state->level){
         SDL_DestroyTexture(hud->level_texture);
         
    }
    
    

}