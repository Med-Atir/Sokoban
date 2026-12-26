/*
 *Cette partie est realisee par Douae Saki
 L'intelligence artificielle a été utilisée comme un outil d'assistance ponctuel pendant le développement, principalement pour :
Clarifier certaines fonctions de la bibliothèque SDL3.
Comprendre les mécanismes de conversion des surfaces en textures.
Améliorer la compréhension de quelques mécanismes techniques, notamment la transparence et le filtrage des textures.
 */
#include "ui/assets.h"

static SDL_Texture *charger_image(SDL_Renderer *renderer, const char *chemin, int transparent)
{
    SDL_Surface *surface = SDL_LoadBMP(chemin);
    if (surface == NULL) {
        SDL_Log("Erreur image %s : %s", chemin, SDL_GetError());
        return NULL;
    }

    if (transparent) {
        SDL_SetSurfaceColorKey(surface, true, SDL_MapSurfaceRGB(surface, 255, 0, 255));
    }

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface); /* on n'a plus besoin de la surface */

    if (texture == NULL) {
        SDL_Log("Erreur texture %s : %s", chemin, SDL_GetError());
        return NULL;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    return texture;
}

int assets_init(Assets *assets, SDL_Renderer *renderer)
{
    if (assets == NULL || renderer == NULL) {
        return 0;
    }

    /* tout a NULL au debut, pour pouvoir liberer sans risque */
    *assets = (Assets){0};

    /* decor : pas de transparence */
    assets->tex_wall   = charger_image(renderer, "assets/img/wall.bmp", 0);
    assets->tex_floor  = charger_image(renderer, "assets/img/floor.bmp", 0);
    assets->tex_target = charger_image(renderer, "assets/img/target.bmp", 0);

    /* caisses et joueur : fond magenta a enlever */
    assets->tex_box            = charger_image(renderer, "assets/img/box.bmp", 1);
    assets->tex_box_target     = charger_image(renderer, "assets/img/box_target.bmp", 1);
    assets->tex_player_up      = charger_image(renderer, "assets/img/player_up.bmp", 1);
    assets->tex_player_down    = charger_image(renderer, "assets/img/player_down.bmp", 1);
    assets->tex_player_left    = charger_image(renderer, "assets/img/player_left.bmp", 1);
    assets->tex_player_right   = charger_image(renderer, "assets/img/player_right.bmp", 1);
    assets->tex_player_default = charger_image(renderer, "assets/img/player_default.bmp", 1);
    assets->tex_background = charger_image(renderer, "assets/img/background.bmp", 0);
    assets->font = TTF_OpenFont("assets/fonts/font.ttf", 24);
    if (assets->font == NULL) {
        SDL_Log("Erreur police : %s", SDL_GetError());
    }

    
    if (!assets->tex_wall || !assets->tex_floor || !assets->tex_target ||
        !assets->tex_box || !assets->tex_box_target ||
        !assets->tex_player_up || !assets->tex_player_down ||
        !assets->tex_player_left || !assets->tex_player_right ||
        !assets->tex_player_default || !assets->font) {
        assets_free(assets);
        return 0;
    }

    return 1;
}

void assets_free(Assets *assets)
{
    if (assets == NULL) {
        return;
    }

    SDL_DestroyTexture(assets->tex_wall);
    SDL_DestroyTexture(assets->tex_floor);
    SDL_DestroyTexture(assets->tex_target);
    SDL_DestroyTexture(assets->tex_box);
    SDL_DestroyTexture(assets->tex_box_target);
    SDL_DestroyTexture(assets->tex_player_up);
    SDL_DestroyTexture(assets->tex_player_down);
    SDL_DestroyTexture(assets->tex_player_left);
    SDL_DestroyTexture(assets->tex_player_right);
    SDL_DestroyTexture(assets->tex_player_default);
    SDL_DestroyTexture(assets->tex_background);

    if (assets->font != NULL) {
        TTF_CloseFont(assets->font);
    }

    *assets = (Assets){0};
}