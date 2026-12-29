#ifndef UI_MENUS_H
#define UI_MENUS_H

#include "ui/ui_audio.h"
#include "core/game.h"
#include "storage/storage.h"
#include <stdbool.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

typedef enum {
    MENU_MAIN,
    MENU_PAUSE,
    MENU_WIN,
    MENU_PLAY,
    MENU_LEVELS,
    MENU_SCORES,
    MENU_REPLAY
} MenuType;

typedef struct {
    MenuType type;
    int total_levels;
    int hovered_btn;
    TTF_Font *font;
    SDL_Texture *background_texture;
    char *replay_moves;
    int replay_step;
    bool replay_playing;
    double replay_timer;
    bool replay_from_game;      // Correction : Claude (Claude Code) - Replay lance en cours de partie : on revient au jeu en quittant
    char score_lines[10][96];   // Correction : Claude (Claude Code) - scores lus une fois a l'ouverture, pas a chaque image
} MenuState;

int  ui_menus_init(MenuState *menu, TTF_Font *font, SDL_Texture *bg);
void ui_menus_destroy(MenuState *menu);

/*  7 fonctions d'affichage */
void ui_MENU_MAIN(SDL_Renderer *r, const MenuState *menu);
void ui_MENU_PAUSE(SDL_Renderer *r, const MenuState *menu);
void ui_MENU_WIN(SDL_Renderer *r, const MenuState *menu);
void ui_MENU_Play(SDL_Renderer *r, const MenuState *menu);
void ui_MENU_LEVELS(SDL_Renderer *r, const MenuState *menu);
void ui_MENU_SCORES(SDL_Renderer *r, const MenuState *menu);
void ui_MENU_REPLAY(SDL_Renderer *r, const MenuState *menu);

/* Gestion de la souris et du replay */
int  ui_menus_handle_event(const SDL_Event *e, SDL_Renderer *r, MenuState *menu, Game_State **state, AudioBank *audio);
void ui_menus_update_replay(MenuState *menu, Game_State *state, double dt);

#endif // UI_MENUS_H
