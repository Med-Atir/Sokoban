/*Cette partie est réalisée par Douae Saki.*/

#ifndef UI_BOARD_H
#define UI_BOARD_H

#include <SDL3/SDL.h>
#include "core/grid.h"
#include "core/game.h"
#include "ui/assets.h"
#include "ui/ui_audio.h"

void ui_board_compute_layout(const Grid *grid, int win_w, int win_h,
                             SDL_FRect *rect, float *tile_size);

void ui_board_render(SDL_Renderer *r, const Assets *a,
                     const Game_State *s, int win_w, int win_h);

void ui_board_handle_event(const SDL_Event *e, Game_State *s, AudioBank *audio);

#endif