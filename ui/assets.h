/*Cette partie est réalisée par Douae Saki.*/

#ifndef ASSETS_H
#define ASSETS_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

typedef struct {
    SDL_Texture *tex_wall;
    SDL_Texture *tex_floor;
    SDL_Texture *tex_target;
    SDL_Texture *tex_box;
    SDL_Texture *tex_box_target;
    SDL_Texture *tex_player_up;
    SDL_Texture *tex_player_down;
    SDL_Texture *tex_player_left;
    SDL_Texture *tex_player_right;
    SDL_Texture *tex_player_default;
    SDL_Texture *tex_background;
    TTF_Font *font;
} Assets;

int assets_init(Assets *assets, SDL_Renderer *renderer);
void assets_free(Assets *assets);

#endif