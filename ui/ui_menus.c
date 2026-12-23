#include "ui_menus.h"
#include <stdio.h>
#include <stdlib.h>
/* 1. cree un bouton */
static void cree_button(SDL_Renderer *r, TTF_Font *font, SDL_FRect rect, const char *label) {
    float tw = 0.0f, th = 0.0f;
    /* 1. Fond sombre */
    SDL_SetRenderDrawColor(r, 24, 28, 38, 255);
    SDL_RenderFillRect(r, &rect);

    /* 2. Bordure simple */
    SDL_SetRenderDrawColor(r, 150, 160, 180, 255);
    SDL_RenderRect(r, &rect);

    /* 3. Texte centré */
    if (font && label) {
        SDL_Color color = { 235, 240, 250, 255 };
        SDL_Surface *surf = TTF_RenderText_Blended(font, label, 0, color);
        if (surf) {
            SDL_Texture *tex = SDL_CreateTextureFromSurface(r, surf);
            if (tex) {
                SDL_GetTextureSize(tex, &tw, &th);
                SDL_FRect dst = {
                    rect.x + (rect.w - tw) / 2.0f,
                    rect.y + (rect.h - th) / 2.0f,
                    tw, th
                };
                SDL_RenderTexture(r, tex, NULL, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_DestroySurface(surf);
        }
    }
}

 /* 2. verifier l emplacement de souris */

static int detect_clic(SDL_FRect rect, float x, float y) {
    if (x >= rect.x && x <= rect.x + rect.w &&
        y >= rect.y && y <= rect.y + rect.h) {
        return 1;
    }
    return 0;
}


 /* 3. pour construire button de Menu_main */

static void get_buttons_rects(float win_w, float win_h , SDL_FRect *btn_PLAY, SDL_FRect *btn_Scores_) {
    float w = 260.0f, h = 55.0f;
    float x = ((float)win_w - w) / 2.0f;
    float y = (float)win_h * 0.45f;

    *btn_PLAY  = (SDL_FRect){ x, y, w, h };
    *btn_Scores_ = (SDL_FRect){ x, y + 75.0f, w, h };
}
 /* 4. initialisation du menu */
int ui_menus_init(MenuState *menu, TTF_Font *font, SDL_Texture *bg) {
    if (!menu || !font) {
        return 0;
    }
    menu->type = MENU_MAIN;
    menu->total_levels = storage_count_levels();
    menu->hovered_btn = -1;
    menu->font = font;
    menu->background_texture = bg;
    menu->replay_moves = NULL;
    menu->replay_step = 0;
    menu->replay_playing = false;
    menu->replay_timer = 0.0;

    return 1;
}
 /* 5.menu Main*/

void ui_MENU_MAIN(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
        SDL_FRect btn_PLAY, btn_Scores;
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);

        if (menu->background_texture) {
            SDL_RenderTexture(r, menu->background_texture, NULL, NULL);
        } else {
            SDL_SetRenderDrawColor(r, 24, 28, 38, 255);
            SDL_RenderClear(r);
        }

        get_buttons_rects((float)win_w, (float)win_h, &btn_PLAY, &btn_Scores);
        cree_button(r, menu->font, btn_PLAY, "PLAY");
        cree_button(r, menu->font, btn_Scores, "Consulter Scores");
    }
}
void ui_MENU_LEVELS(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
        int win_w = 0, win_h = 0;
        float w = 150.0f, h = 50.0f, gap = 10.0f;
        float start_x = ((float)win_w - (5.0f * w + 4.0f * gap)) / 2.0f;
        float start_y = 140.0f;
        char tex[32];
        SDL_FRect btn_level;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);

        if (menu->background_texture) {
            SDL_RenderTexture(r, menu->background_texture, NULL, NULL);
        } else {
            SDL_SetRenderDrawColor(r, 24, 28, 38, 255);
            SDL_RenderClear(r);
        }

        for (int i = 0; i < menu->total_levels; ++i) {
            int col = i % 5;
            int row = i / 5;
            float x = start_x + col * (w + gap);
            float y = start_y + row * (h + gap);
            btn_level = (SDL_FRect){ x, y, w, h };
            snprintf(tex, sizeof(tex), "Level %d", i + 1);
            cree_button(r, menu->font, btn_level, tex);
        }
        SDL_FRect btn_retour = { 20.0f, (float)win_h - 60.0f, 140.0f, 45.0f };
        cree_button(r, menu->font, btn_retour, "Retour");
    }
}
void ui_MENU_Play(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu){

    int win_w = 0, win_h = 0;
    const char *Tab[6] = { "Undo", "Redo", "Reset", "Hint", "Replay", "Pause" };
    SDL_FRect btn_play;

    SDL_GetRenderOutputSize(r, &win_w, &win_h);

    SDL_FRect bandeau = { 0.0f, (float)win_h - 56.0f, (float)win_w, 56.0f };
    SDL_SetRenderDrawColor(r, 18, 22, 30, 255);
    SDL_RenderFillRect(r, &bandeau);

    float w = (float)win_w / 7.0f;
    float h = 36.0f;
    float esp = w / 7.0f;
    float y = (float)win_h - 46.0f;

    for (int i = 0; i < 6; i++) {
        float x = esp + i * (w + esp);
        btn_play = (SDL_FRect){ x, y, w, h };
        cree_button(r, menu->font, btn_play, Tab[i]);
    }
}
}
void ui_MENU_WIN(SDL_Renderer *r, const MenuState *menu){
    
}