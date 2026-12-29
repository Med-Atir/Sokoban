#include "ui/ui_menus.h"
#include <stdio.h>
#include <stdlib.h>

/* 1. cree un bouton */
/*
 * Dessine un bouton : un rectangle sombre avec une bordure claire, et le
 * texte label centré dedans.
 */
static void cree_button(SDL_Renderer *r, TTF_Font *font, SDL_FRect rect, const char *label) {
    float tw = 0.0f, th = 0.0f;
    /* Fond sombre */
    SDL_SetRenderDrawColor(r, 24, 28, 38, 255);
    SDL_RenderFillRect(r, &rect);

    /* Bordure simple */
    SDL_SetRenderDrawColor(r, 150, 160, 180, 255);
    SDL_RenderRect(r, &rect);

    /* Texte centré */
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
/*
 * Retour : 1 si le point (x, y) du clic est dans le rectangle rect, 0 sinon.
 */
static int detect_clic(SDL_FRect rect, float x, float y) {
    if (x >= rect.x && x <= rect.x + rect.w &&
        y >= rect.y && y <= rect.y + rect.h) {
        return 1;
    }
    return 0;
}

/* 3. pour construire button de Menu_main */
/*
 * Calcule la position des boutons PLAY et Consulter Scores, centrés dans la
 * fenêtre. La même fonction sert au dessin et au clic, pour qu'ils restent
 * toujours au même endroit.
 */
static void get_buttons_rects(float win_w, float win_h, SDL_FRect *btn_PLAY, SDL_FRect *btn_Scores_) {
    float w = 260.0f, h = 55.0f;
    float x = ((float)win_w - w) / 2.0f;
    float y = (float)win_h * 0.45f;

    *btn_PLAY    = (SDL_FRect){ x, y, w, h };
    *btn_Scores_ = (SDL_FRect){ x, y + 75.0f, w, h };
}

/* Positions des 3 boutons verticaux pour PAUSE et WIN */
/*
 * Les 3 rectangles sont centrés horizontalement et verticalement, séparés de 20 px.
 */
static void get_center_3_rects(int win_w, int win_h, SDL_FRect rects[3]) {
    float w = 280.0f, h = 50.0f, esp = 20.0f;
    float x = ((float)win_w - w) / 2.0f;
    float start_y = ((float)win_h - (3.0f * h + 2.0f * esp)) / 2.0f;

    for (int i = 0; i < 3; i++) {
        rects[i] = (SDL_FRect){ x, start_y + i * (h + esp), w, h };
    }
}

/* Position du bouton Retour en bas à gauche (LEVELS et SCORES) */
/*
 * Retour : le rectangle du bouton Retour (140 x 45 px, à 20 px du bord gauche).
 */
static SDL_FRect get_back_rect(int win_h) {
    return (SDL_FRect){ 20.0f, (float)win_h - 60.0f, 140.0f, 45.0f };
}

/* Positions des 2 boutons de contrôle du Replay en bas */
/*
 * rects[0] : Lecture / Pause, rects[1] : Quitter Replay, centrés en bas.
 */
static void get_replay_rects(int win_w, int win_h, SDL_FRect rects[2]) {
    float w = 160.0f, h = 40.0f, esp = 20.0f;
    float start_x = ((float)win_w - (2.0f * w + esp)) / 2.0f;
    float y = (float)win_h - 50.0f;

    rects[0] = (SDL_FRect){ start_x, y, w, h };
    rects[1] = (SDL_FRect){ start_x + w + esp, y, w, h };
}

/* 4. initialisation du menu */
/*
 * Met le menu sur l'écran principal, compte les niveaux disponibles et
 * remet à zéro l'état du Replay. bg est l'image de fond des menus.
 * Retour : 1 si tout va bien, 0 si menu ou font est NULL.
 */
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
    menu->replay_from_game = false; // Correction : Claude (Claude Code)

    return 1;
}

/* Correction : Claude (Claude Code) - lit les records une seule fois, a l'ouverture du menu Scores */
/*
 * Prépare le texte des 10 premières lignes du menu Scores
 * ("Level 3 : 981 pts | 6 pas | 2 poussees | 1.1 s" ou "Level 4 : Aucun record").
 */
static void load_score_lines(MenuState *menu) {
    int max_show = (menu->total_levels > 10) ? 10 : menu->total_levels;
    for (int i = 0; i < max_show; i++) {
        Score sc = { 0 };
        if (storage_load_score(i + 1, &sc)) {
            /* Correction : Claude (Claude Code) - affiche aussi le score (points), qui decide du record */
            snprintf(menu->score_lines[i], sizeof(menu->score_lines[i]),
                     "Level %d : %d pts | %d pas | %d poussees | %.1f s",
                     i + 1, sc.value, sc.best_steps, sc.best_pushes, sc.best_time);
            storage_free_score(&sc);
        } else {
            snprintf(menu->score_lines[i], sizeof(menu->score_lines[i]), "Level %d : Aucun record", i + 1);
        }
    }
}

/* 5. menu Main */
/*
 * Dessine le menu principal : l'image de fond et les boutons PLAY et
 * Consulter Scores.
 */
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

/* 6. menu Levels */
/*
 * Dessine un bouton par niveau, 5 par ligne, sous l'étoile de l'image de fond,
 * et le bouton Retour.
 */
void ui_MENU_LEVELS(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);

        float w = 150.0f, h = 50.0f, gap = 10.0f;
        float start_x = ((float)win_w - (5.0f * w + 4.0f * gap)) / 2.0f;
        float start_y = (float)win_h * 0.35f; // Correction : Claude (Claude Code) - boutons sous l'etoile du fond
        char tex[32];
        SDL_FRect btn_level;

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
        cree_button(r, menu->font, get_back_rect(win_h), "Retour");
    }
}

/* 7. barre du bas pendant le jeu */
/*
 * Dessine la barre du bas pendant la partie, avec 6 boutons :
 * Undo, Redo, Reset, Hint, Replay, Pause.
 */
void ui_MENU_Play(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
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

/* 8. menu Victoire */
/*
 * Dessine l'écran de victoire : le titre "NIVEAU TERMINE !" et les boutons
 * Niveau Suivant, Solution Optimale et Menu Principal.
 */
void ui_MENU_WIN(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);

        if (menu->background_texture) {
            SDL_RenderTexture(r, menu->background_texture, NULL, NULL);
        } else {
            SDL_SetRenderDrawColor(r, 24, 28, 38, 255);
            SDL_RenderClear(r);
        }

        if (menu->font) {
            SDL_Color couleur_titre = { 70, 20, 110, 255 };
            SDL_Surface *s = TTF_RenderText_Blended(menu->font, "NIVEAU TERMINE !", 0,couleur_titre);
            if (s) {
                SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
                if (t) {
                    float tw = 0.0f, th = 0.0f;
                    SDL_GetTextureSize(t, &tw, &th);
                    SDL_FRect dst = { ((float)win_w - tw) / 2.0f, (float)win_h * 0.20f, tw, th };
                    SDL_RenderTexture(r, t, NULL, &dst);
                    SDL_DestroyTexture(t);
                }
                SDL_DestroySurface(s);
            }
        }

        SDL_FRect rects[3];
        get_center_3_rects(win_w, win_h, rects);
        const char *labels[3] = { "Niveau Suivant", "Solution Optimale", "Menu Principal" };

        for (int i = 0; i < 3; i++) {
            cree_button(r, menu->font, rects[i], labels[i]);
        }
    }
}
/* 9. menu Pause */
/*
 * Dessine un voile sombre par-dessus le plateau et les boutons Reprendre,
 * Recommencer et Menu Principal.
 */
void ui_MENU_PAUSE(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);

        /* Voile sombre semi-transparent par-dessus le plateau */
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 10, 12, 18, 200);
        SDL_FRect overlay = { 0.0f, 0.0f, (float)win_w, (float)win_h };
        SDL_RenderFillRect(r, &overlay);

        SDL_FRect rects[3];
        get_center_3_rects(win_w, win_h, rects);
        const char *labels[3] = { "Reprendre", "Recommencer", "Menu Principal" };

        for (int i = 0; i < 3; i++) {
            cree_button(r, menu->font, rects[i], labels[i]);
        }
    }
}

/* 10. menu Scores */
/*
 * Dessine une ligne par niveau (10 au maximum) avec son record, et le bouton
 * Retour. Les lignes ont été préparées par load_score_lines.
 */
void ui_MENU_SCORES(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);

        if (menu->background_texture) {
            SDL_RenderTexture(r, menu->background_texture, NULL, NULL);
        } else {
            SDL_SetRenderDrawColor(r, 24, 28, 38, 255);
            SDL_RenderClear(r);
        }

        int max_show = (menu->total_levels > 10) ? 10 : menu->total_levels;

        for (int i = 0; i < max_show; i++) {
            SDL_FRect box = { ((float)win_w - 820.0f) / 2.0f, (float)win_h * 0.30f + i * 44.0f, 820.0f, 36.0f }; // Correction : Claude (Claude Code) - sous l'etoile du fond, assez large pour "Level 10", le score et les grands nombres
            cree_button(r, menu->font, box, menu->score_lines[i]); // Correction : Claude (Claude Code) - lignes deja chargees
        }

        cree_button(r, menu->font, get_back_rect(win_h), "Retour");
    }
}

/* 11. menu Replay */
/*
 * Dessine la barre du Replay en bas : Lecture / Pause et Quitter Replay.
 * Le plateau lui-même est dessiné par ui_board_render.
 */
void ui_MENU_REPLAY(SDL_Renderer *r, const MenuState *menu) {
    if (r && menu) {
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);

        SDL_FRect bandeau = { 0.0f, (float)win_h - 60.0f, (float)win_w, 60.0f };
        SDL_SetRenderDrawColor(r, 18, 22, 30, 255);
        SDL_RenderFillRect(r, &bandeau);

        SDL_FRect rects[2];
        get_replay_rects(win_w, win_h, rects);

        cree_button(r, menu->font, rects[0], menu->replay_playing ? "Pause" : "Lecture");
        cree_button(r, menu->font, rects[1], "Quitter Replay");
    }
}

/* 12. avancement automatique du Replay */
/*
 * Appelée à chaque image pendant le Replay : joue le coup suivant toutes les
 * 0,4 seconde, et arrête la lecture à la fin des coups.
 */
void ui_menus_update_replay(MenuState *menu, Game_State *state, double dt) {
    if (menu && state && menu->replay_playing && menu->replay_moves) {
        menu->replay_timer += dt;
        if (menu->replay_timer >= 0.4) {
            menu->replay_timer = 0.0;
            if (!game_step_play(state, menu->replay_moves, menu->replay_step)) {
                menu->replay_playing = false;
            } else {
                menu->replay_step++;
            }
        }
    }
}

/* 13. gestion des clics souris */
/*
 * Traite un clic de souris selon le menu affiché :
 *   - MAIN : PLAY ou Scores ;
 *   - LEVELS : lance le niveau choisi (l'ancienne partie est détruite) ;
 *   - PLAY : les 6 boutons de la barre du bas ;
 *   - PAUSE, WIN, SCORES, REPLAY : les boutons de chaque écran.
 * state est un pointeur sur la partie, car elle peut être recréée ici.
 * Le son du clic est joué dès qu'un bouton a été touché.
 * Retour : 1 si le clic a été utilisé par un menu, 0 sinon.
 */
int ui_menus_handle_event(const SDL_Event *e, SDL_Renderer *r, MenuState *menu, Game_State **state, AudioBank *audio) {
    int handled = 0;

    if (e && r && menu && e->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        int win_w = 0, win_h = 0;
        SDL_GetRenderOutputSize(r, &win_w, &win_h);
        float mx = e->button.x;
        float my = e->button.y;

        if (menu->type == MENU_MAIN) {
            SDL_FRect btn_PLAY, btn_Scores_;
            get_buttons_rects((float)win_w, (float)win_h, &btn_PLAY, &btn_Scores_);

            if (detect_clic(btn_PLAY, mx, my)) {
                menu->type = MENU_LEVELS;
                handled = 1;
            } else if (detect_clic(btn_Scores_, mx, my)) {
                load_score_lines(menu); // Correction : Claude (Claude Code)
                menu->type = MENU_SCORES;
                handled = 1;
            }
        }
        else if (menu->type == MENU_LEVELS) {
            float w = 150.0f, h = 50.0f, gap = 10.0f;
            float start_x = ((float)win_w - (5.0f * w + 4.0f * gap)) / 2.0f;
            float start_y = (float)win_h * 0.35f; // Correction : Claude (Claude Code) - meme position que l'affichage

            for (int i = 0; i < menu->total_levels && !handled; i++) {
                int col = i % 5;
                int row = i / 5;
                SDL_FRect btn_lvl = { start_x + col * (w + gap), start_y + row * (h + gap), w, h };

                if (detect_clic(btn_lvl, mx, my)) {
                    if (state) {
                        if (*state) game_destroy(*state);
                        *state = game_init(i + 1);
                        if (*state) menu->type = MENU_PLAY;
                    }
                    handled = 1;
                }
            }
            if (!handled && detect_clic(get_back_rect(win_h), mx, my)) {
                menu->type = MENU_MAIN;
                handled = 1;
            }
        }
        else if (menu->type == MENU_PLAY && state && *state) {
            float w = (float)win_w / 7.0f;
            float h = 36.0f;
            float esp = w / 7.0f;
            float y = (float)win_h - 46.0f;

            for (int i = 0; i < 6 && !handled; i++) {
                SDL_FRect btn = { esp + i * (w + esp), y, w, h };
                if (detect_clic(btn, mx, my)) {
                    switch (i) {
                        case 0:
                            game_undo(*state);
                            break;
                        case 1:
                            game_redo(*state);
                            break;
                        case 2:
                            game_reset(*state);
                            break;
                        case 3:
                            game_hint(*state);
                            break;
                        case 4:
                            free(menu->replay_moves);
                            menu->replay_moves = game_replay(*state);
                            if (menu->replay_moves) {
                                /* Correction : Claude (Claude Code) - le reset ne doit pas rendre les quotas ni remettre le chrono a 0 */
                                double time_kept = (*state)->time;
                                int undo_kept = (*state)->undo_remaining;
                                int hint_kept = (*state)->hint_remaining;
                                game_reset(*state);
                                (*state)->time = time_kept;
                                (*state)->undo_remaining = undo_kept;
                                (*state)->hint_remaining = hint_kept;
                                menu->replay_from_game = true;
                                menu->replay_step = 0;
                                menu->replay_playing = true;
                                menu->replay_timer = 0.0;
                                menu->type = MENU_REPLAY;
                            }
                            break;
                        case 5:
                            game_pause(*state);
                            menu->type = MENU_PAUSE;
                            break;
                    }
                    handled = 1;
                }
            }
        }
        else if (menu->type == MENU_PAUSE && state && *state) {
            SDL_FRect rects[3];
            get_center_3_rects(win_w, win_h, rects);

            if (detect_clic(rects[0], mx, my)) {
                game_pause(*state);
                menu->type = MENU_PLAY;
                handled = 1;
            } else if (detect_clic(rects[1], mx, my)) {
                game_reset(*state);
                menu->type = MENU_PLAY;
                handled = 1;
            } else if (detect_clic(rects[2], mx, my)) {
                menu->type = MENU_MAIN;
                handled = 1;
            }
        }
        else if (menu->type == MENU_WIN && state && *state) {
            SDL_FRect rects[3];
            get_center_3_rects(win_w, win_h, rects);

            if (detect_clic(rects[0], mx, my)) {
                int next = (*state)->level + 1;
                if (next <= menu->total_levels) {
                    game_destroy(*state);
                    *state = game_init(next);
                    menu->type = (*state != NULL) ? MENU_PLAY : MENU_MAIN; // Correction : Claude (Claude Code) - niveau non charge : retour au menu
                } else {
                    menu->type = MENU_MAIN;
                }
                handled = 1;
            } else if (detect_clic(rects[1], mx, my)) {
                free(menu->replay_moves);
                menu->replay_moves = game_get_optimal_chemin(*state); // Correction : Claude (Claude Code) - avant le reset, tant que status == WON
                if (menu->replay_moves) {
                    game_reset(*state);
                    menu->replay_from_game = false;
                    menu->replay_step = 0;
                    menu->replay_playing = true;
                    menu->replay_timer = 0.0;
                    menu->type = MENU_REPLAY;
                }
                handled = 1;
            } else if (detect_clic(rects[2], mx, my)) {
                menu->type = MENU_MAIN;
                handled = 1;
            }
        }
        else if (menu->type == MENU_SCORES) {
            if (detect_clic(get_back_rect(win_h), mx, my)) {
                menu->type = MENU_MAIN;
                handled = 1;
            }
        }
        else if (menu->type == MENU_REPLAY) {
            SDL_FRect rects[2];
            get_replay_rects(win_w, win_h, rects);

            if (detect_clic(rects[0], mx, my)) {
                menu->replay_playing = !menu->replay_playing;
                handled = 1;
            } else if (detect_clic(rects[1], mx, my)) {
                menu->replay_playing = false;
                menu->type = MENU_MAIN;
                /* Correction : Claude (Claude Code) - Replay lance en jeu : on rejoue la fin d'un coup et on reprend la partie */
                if (menu->replay_from_game && state && *state && menu->replay_moves) {
                    while (game_step_play(*state, menu->replay_moves, menu->replay_step))
                        menu->replay_step++;
                    menu->type = MENU_PLAY;
                }
                menu->replay_from_game = false;
                if (menu->replay_moves) {
                    free(menu->replay_moves);
                    menu->replay_moves = NULL;
                }
                handled = 1;
            }
        }

        /* Joue automatiquement le son SFX_CLICK dès qu'un bouton a été cliqué */
        if (handled && audio) {
            ui_audio_play(audio, SFX_CLICK);
        }
    }

    return handled;
}

/* 14. liberation memoire */
/*
 * Libère les coups du Replay s'il en reste en mémoire.
 */
void ui_menus_destroy(MenuState *menu) {
    if (menu && menu->replay_moves) {
        free(menu->replay_moves);
        menu->replay_moves = NULL;
    }
}
