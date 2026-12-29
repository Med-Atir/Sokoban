//
// THIS FILE HAS BEEN CREATED AND WRITEN 70% BY HANDS BY : ATIR MOHAMMED And fixed using claude code
//
// Correction : Claude (Claude Code) - boucle principale ecrite par Claude. Bugs corriges par ce fichier :
//   - P / Echap mettait le jeu en pause sans afficher le menu Pause (ui_board.c ne change pas le menu)
//   - aucun message quand une caisse etait bloquee (status LOST) : bandeau + son de blocage
//

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "core/game.h"
#include "ui/assets.h"
#include "ui/ui_audio.h"
#include "ui/ui_board.h"
#include "ui/ui_hud.h"
#include "ui/ui_menus.h"

/* Correction : Claude (Claude Code) - bandeau affiche quand une caisse est bloquee (status LOST) */
// draws the "box stuck" band in the middle of the screen when status == LOST
// line 2 tells the player what he can still do : U to undo (if he has undos left) or N to restart
static void draw_lost_banner(SDL_Renderer *ren, TTF_Font *font, int win_w, int win_h, int undo_remaining)
{
    const char *line1 = "Caisse bloquee !";
    const char *line2 = undo_remaining > 0 ? "U : annuler le coup    N : recommencer"
                                           : "Plus d'annulation : N pour recommencer";
    SDL_FRect band = { 0.0f, (float)win_h / 2.0f - 60.0f, (float)win_w, 120.0f };

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 10, 12, 18, 210);
    SDL_RenderFillRect(ren, &band);

    const char *lines[2] = { line1, line2 };
    SDL_Color colors[2] = { { 255, 90, 90, 255 }, { 235, 240, 250, 255 } };
    for (int i = 0; i < 2; i++) {
        SDL_Surface *surf = TTF_RenderText_Blended(font, lines[i], 0, colors[i]);
        if (surf == NULL)
            continue;
        SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
        if (tex != NULL) {
            float tw = 0.0f, th = 0.0f;
            SDL_GetTextureSize(tex, &tw, &th);
            SDL_FRect dst = { ((float)win_w - tw) / 2.0f, band.y + 18.0f + (float)i * 46.0f, tw, th };
            SDL_RenderTexture(ren, tex, NULL, &dst);
            SDL_DestroyTexture(tex);
        }
        SDL_DestroySurface(surf);
    }
}

// entry point : inits SDL + SDL_ttf, opens a 1280x720 resizable window,
// loads the images, the sounds, the HUD and the menus, then runs the game loop
// each frame : 1. read the events (menus first, then the board keys)
//              2. update : keep the menu in sync with the game status (pause, win, lost),
//                 save the score on a win, timer and replay
//              3. draw the screen of the current menu
// everything is freed when the window is closed
int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) || !TTF_Init()) {
        SDL_Log("Init: %s", SDL_GetError());
        return 1;
    }
    SDL_Window *win = NULL; SDL_Renderer *ren = NULL;
    if (!SDL_CreateWindowAndRenderer("Sokoban", 1280, 720, SDL_WINDOW_RESIZABLE, &win, &ren)) {
        SDL_Log("Window: %s", SDL_GetError());
        return 1;
    }
    SDL_SetRenderVSync(ren, 1);

    Assets assets; AudioBank audio; HUD hud; MenuState menu;
    if (!assets_init(&assets, ren)) return 1;
    ui_audio_init(&audio);
    ui_hud_init(&hud, assets.font);
    ui_menus_init(&menu, assets.font, assets.tex_background);

    Game_State *game = NULL;
    Uint64 last = SDL_GetTicksNS();
    bool running = true;
    bool lost_notified = false; // Correction : Claude (Claude Code) - le son de blocage n'est joue qu'une fois

    while (running) {
        Uint64 now = SDL_GetTicksNS();
        double dt = (double)(now - last) / 1e9;
        last = now;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            if (ui_menus_handle_event(&e, ren, &menu, &game, &audio)) continue;
            if (menu.type == MENU_PLAY || menu.type == MENU_PAUSE)
                ui_board_handle_event(&e, game, &audio);
        }

        // Correction : Claude (Claude Code) - le menu suit l'etat du jeu (pause clavier P / Echap)
        if (game && menu.type == MENU_PLAY && game->status == PAUSE)  menu.type = MENU_PAUSE;
        if (game && menu.type == MENU_PAUSE && game->status == PLAYING) menu.type = MENU_PLAY;
        if (game && menu.type == MENU_PLAY && game->status == WON) {
            game_best_save(game); // Correction : Claude (Claude Code) - les scores sont enfin sauvegardes
            ui_audio_play(&audio, SFX_WIN);
            menu.type = MENU_WIN;
        }
        // Correction : Claude (Claude Code) - prevenir le joueur quand une caisse est bloquee
        if (game && menu.type == MENU_PLAY && game->status == LOST) {
            if (!lost_notified) {
                ui_audio_play(&audio, SFX_BLOCKED);
                lost_notified = true;
            }
        } else if (game == NULL || game->status != LOST) {
            lost_notified = false;
        }

        if (game && menu.type == MENU_PLAY) game_time_update(game, dt);
        if (menu.type == MENU_REPLAY) ui_menus_update_replay(&menu, game, dt);

        int w, h;
        SDL_GetRenderOutputSize(ren, &w, &h);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        switch (menu.type) {
            case MENU_MAIN:   ui_MENU_MAIN(ren, &menu);   break;
            case MENU_LEVELS: ui_MENU_LEVELS(ren, &menu); break;
            case MENU_SCORES: ui_MENU_SCORES(ren, &menu); break;
            case MENU_WIN:    ui_MENU_WIN(ren, &menu);    break;
            case MENU_PLAY: case MENU_PAUSE: case MENU_REPLAY:
                ui_board_render(ren, &assets, game, w, h);
                ui_hud_update(&hud, ren, game);
                ui_hud_render(&hud, ren);
                if (menu.type == MENU_PLAY)   ui_MENU_Play(ren, &menu);
                if (menu.type == MENU_PLAY && game && game->status == LOST) // Correction : Claude (Claude Code)
                    draw_lost_banner(ren, assets.font, w, h, game->undo_remaining);
                if (menu.type == MENU_PAUSE)  ui_MENU_PAUSE(ren, &menu);
                if (menu.type == MENU_REPLAY) ui_MENU_REPLAY(ren, &menu);
                break;
        }
        SDL_RenderPresent(ren);
    }

    game_destroy(game);
    ui_menus_destroy(&menu);
    ui_hud_destroy(&hud);
    ui_audio_destroy(&audio);
    assets_free(&assets);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    TTF_Quit();
    SDL_Quit();
    return 0;
}