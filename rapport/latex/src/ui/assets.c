/*
 *Cette partie est realisee par Douae Saki
L'intelligence artificielle a été utilisée après plusieurs tentatives de rédaction du code,
comme un outil de vérification et de correction, afin de prévenir les problèmes liés à la gestion de la mémoire,
notamment ceux pouvant survenir lors de la manipulation des ressources à travers des pointeurs.
 */
#include "ui/assets.h"

/*
 * charger_image : charge une image .bmp et la transforme en texture SDL.
 * Si transparent vaut 1, la couleur magenta (255, 0, 255) devient
 * transparente : c'est le fond des sprites des caisses et du joueur.
 * Le filtre NEAREST garde les pixels nets quand l'image est agrandie.
 * Retour : la texture, ou NULL si le fichier est introuvable (erreur affichée).
 */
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
    SDL_DestroySurface(surface);
    if (texture == NULL) {
        SDL_Log("Erreur texture %s : %s", chemin, SDL_GetError());
        return NULL;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    return texture;
}

/*
 * assets_init : charge toutes les ressources du jeu : les 11 images
 * (mur, sol, cible, caisse, caisse sur cible, joueur dans 4 directions et par
 * défaut, fond des menus) et la police font.ttf en taille 24.
 * Retour : 1 si tout est chargé ; 0 si une ressource manque (tout ce qui a
 * déjà été chargé est libéré et le jeu ne démarre pas).
 */
int assets_init(Assets *assets, SDL_Renderer *renderer)
{
    if (assets == NULL || renderer == NULL) {
        return 0;
    }

/* cette ligne a ete ajoutee a l aide de ai : il faut initialiser la structure a zero
 * et grace a cette initialisation , les ressources qui n ont pas encore ete chargees sont deja a NULL .
 * Ainsi , lorsqu on appelle assets_free(assets) on peut detruire les ressources chargees sans essayer d utiliser des
 * adreeses memoire indeterminees . C est ce qu on appelle securiser l initialisation de la structure. */
    *assets = (Assets){0};


    assets->tex_wall   = charger_image(renderer, "assets/img/wall.bmp", 0);
    assets->tex_floor  = charger_image(renderer, "assets/img/floor.bmp", 0);
    assets->tex_target = charger_image(renderer, "assets/img/target.bmp", 0);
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
/* ce bloc a ete ajoutee a l aide de ai, la raison pour laquelle ce bloc est necessaire :
 * Parce que le jeu a besoin de toutes ces ressources pour fonctionner correctement.
 * Si une image manque le jeu risque de ne pas pouvoir afficher correctement certains éléments.
 * Donc on fait arrêter l'initialisation plutôt que continuer avec des ressources manquantes.*/
    
    if (!assets->tex_wall || !assets->tex_floor || !assets->tex_target ||
        !assets->tex_box || !assets->tex_box_target ||
        !assets->tex_player_up || !assets->tex_player_down ||
        !assets->tex_player_left || !assets->tex_player_right ||
        !assets->tex_player_default || !assets->font || !assets->tex_background) {
        assets_free(assets);
        return 0;
    }

    return 1;
}
/* fin du bloc*/
/*
 * assets_free : détruit toutes les textures et ferme la police, puis remet la
 * structure à zéro. SDL_DestroyTexture accepte NULL, on peut donc l'appeler
 * même si le chargement s'est arrêté au milieu.
 */
void assets_free(Assets *assets){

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