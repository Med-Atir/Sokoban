#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include <SDL3/SDL.h>

typedef enum {
    TEX_WALL,
    TEX_FLOOR,
    TEX_TARGET,
    TEX_BOX,
    TEX_BOX_ON_TARGET,
    TEX_PLAYER_UP,
    TEX_PLAYER_DOWN,
    TEX_PLAYER_LEFT,
    TEX_PLAYER_RIGHT,
    TEX_COUNT
} TextureId;

bool assets_init(SDL_Renderer *renderer);
void assets_free(void);
bool assets_set_theme(int theme);
SDL_Texture *assets_get_texture(TextureId id);

#endif