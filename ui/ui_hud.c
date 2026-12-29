#include "ui/ui_hud.h"
#include <stdio.h>

#define HUD_HEIGHT 56.0f

/*
 * ui_hud_init : prépare le HUD (barre d'informations en haut de l'écran).
 * Les valeurs mémorisées sont mises à -1 pour que toutes les textures soient
 * créées au premier ui_hud_update.
 * Retour : 1 si tout va bien, 0 si hud ou font est NULL.
 */
int ui_hud_init(HUD *hud, TTF_Font *font) {
    if (!hud || !font) return 0;

    hud->font = font;
    hud->level_texture  = NULL;
    hud->moves_texture  = NULL;
    hud->timer_texture  = NULL;
    hud->quotas_texture = NULL;

    hud->level          = -1;
    hud->steps          = -1;
    hud->pushes         = -1;
    hud->seconds        = -1;
    hud->undo_remaining = -1;
    hud->hint_remaining = -1;

    return 1;
}

/*
 * ui_hud_update : met à jour les 4 textes du HUD (niveau, pas et poussées,
 * temps mm:ss, quotas Undo et Hint).
 * Une texture n'est recréée que si sa valeur a changé depuis l'image
 * précédente : on évite de redessiner le texte 60 fois par seconde.
 */
void ui_hud_update( HUD *hud, SDL_Renderer *renderer, const Game_State *state) {
    if (hud != NULL && renderer != NULL && state != NULL && hud->font != NULL) {
        SDL_Color blanc = { 255, 255, 255, 255 };
        char buf[64];

        if (hud->level != state->level) {
            hud->level = state->level;
            if (hud->level_texture) SDL_DestroyTexture(hud->level_texture);
            snprintf(buf, sizeof(buf), "Niveau : %d", hud->level);
            SDL_Surface *surf = TTF_RenderText_Blended(hud->font, buf, 0, blanc);
            if (surf) {
                hud->level_texture = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_DestroySurface(surf);
            }
        }

        if (hud->steps != state->steps || hud->pushes != state->pushes) {
            hud->steps = state->steps;
            hud->pushes = state->pushes;
            if (hud->moves_texture) SDL_DestroyTexture(hud->moves_texture);
            snprintf(buf, sizeof(buf), "Pas : %d   Poussees : %d", hud->steps, hud->pushes);
            SDL_Surface *surf = TTF_RenderText_Blended(hud->font, buf, 0, blanc);
            if (surf) {
                hud->moves_texture = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_DestroySurface(surf);
            }
        }

        int sec = (int)state->time;
        if (hud->seconds != sec) {
            hud->seconds = sec;
            if (hud->timer_texture) SDL_DestroyTexture(hud->timer_texture);
            snprintf(buf, sizeof(buf), "Temps : %02d:%02d", sec / 60, sec % 60);
            SDL_Surface *surf = TTF_RenderText_Blended(hud->font, buf, 0, blanc);
            if (surf) {
                hud->timer_texture = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_DestroySurface(surf);
            }
        }

        if (hud->undo_remaining != state->undo_remaining || hud->hint_remaining != state->hint_remaining) {
            hud->undo_remaining = state->undo_remaining;
            hud->hint_remaining = state->hint_remaining;
            if (hud->quotas_texture) SDL_DestroyTexture(hud->quotas_texture);
            snprintf(buf, sizeof(buf), "Undo : %d    Hint : %d ", hud->undo_remaining, hud->hint_remaining);
            SDL_Surface *surf = TTF_RenderText_Blended(hud->font, buf, 0, blanc);
            if (surf) {
                hud->quotas_texture = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_DestroySurface(surf);
            }
        }
    }
}

/*
 * ui_hud_render : dessine le bandeau sombre de 56 px en haut de la fenêtre,
 * puis les 4 textes, placés en proportion de la largeur de la fenêtre.
 */
void ui_hud_render(const HUD *hud, SDL_Renderer *renderer) {
    if (hud != NULL && renderer != NULL) {
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(renderer, &win_w, &win_h);

        SDL_FRect bandeau = { 0.0f, 0.0f, (float)win_w, HUD_HEIGHT };
        SDL_SetRenderDrawColor(renderer, 30, 34, 42, 255);
        SDL_RenderFillRect(renderer, &bandeau);

        float w = 0.0f, h = 0.0f;

        if (hud->level_texture) {
            SDL_GetTextureSize(hud->level_texture, &w, &h);
            SDL_FRect pos = { 20.0f, (HUD_HEIGHT - h) / 2.0f, w, h };
            SDL_RenderTexture(renderer, hud->level_texture, NULL, &pos);
        }
        if (hud->moves_texture) {
            SDL_GetTextureSize(hud->moves_texture, &w, &h);
            SDL_FRect pos = { win_w * 0.22f, (HUD_HEIGHT - h) / 2.0f, w, h };
            SDL_RenderTexture(renderer, hud->moves_texture, NULL, &pos);
        }
        if (hud->timer_texture) {
            SDL_GetTextureSize(hud->timer_texture, &w, &h);
            SDL_FRect pos = { win_w * 0.55f, (HUD_HEIGHT - h) / 2.0f, w, h };
            SDL_RenderTexture(renderer, hud->timer_texture, NULL, &pos);
        }
        if (hud->quotas_texture) {
            SDL_GetTextureSize(hud->quotas_texture, &w, &h);
            SDL_FRect pos = { win_w * 0.75f, (HUD_HEIGHT - h) / 2.0f, w, h };
            SDL_RenderTexture(renderer, hud->quotas_texture, NULL, &pos);
        }
    }
}

/*
 * ui_hud_destroy : détruit les 4 textures du HUD (la police appartient à
 * assets.c, elle n'est pas fermée ici).
 */
void ui_hud_destroy(HUD *hud) {
    if (hud != NULL) {
        if (hud->level_texture)  SDL_DestroyTexture(hud->level_texture);
        if (hud->moves_texture)  SDL_DestroyTexture(hud->moves_texture);
        if (hud->timer_texture)  SDL_DestroyTexture(hud->timer_texture);
        if (hud->quotas_texture) SDL_DestroyTexture(hud->quotas_texture);

        hud->level_texture  = NULL;
        hud->moves_texture  = NULL;
        hud->timer_texture  = NULL;
        hud->quotas_texture = NULL;
    }
}
