/*
 * Cette partie est réalisée par Douae Saki.
 * L'intelligence artificielle a été utilisée comme outil d'assistance pour
 * le calcul du placement du plateau, le rendu SDL3 et la gestion du clavier.
 * Les passages concernés sont signalés par des blocs "Prompt IA / Résultat IA".
 */
#include "ui/ui_board.h"

/* le plateau est centré entre les deux apres discussion avec houssein.
    */
#define BOARD_TOP_MARGIN    56.0f
#define BOARD_BOTTOM_MARGIN 56.0f

#define GRID_CELL(g, r, c) ((g)->matrice[(r)][(c)])

/*
 * Prompt IA : "Agis comme un professionnel en SDL3 et en C. J ai besoin d une fonction
 * qui calcule la taille d'une case et la zone du plateau pour que la grille
 * soit centrée dans la fenêtre, entre deux barres de 56 pixels"
 * Résultat IA : on prend le plus petit des deux rapports (largeur disponible /
 * colonnes, hauteur disponible / lignes) pour que la grille tienne dans les
 * deux sens. La taille de case est arrondie à l'entier pour garder les pixels
 * nets, puis le plateau est centré dans la zone libre.
 */
/*
 * ui_board_compute_layout : calcule la zone du plateau (*rect) et la taille
 * d'une case (*tile_size) pour une fenêtre de win_w x win_h pixels.
 * Le plateau est placé entre le HUD (56 px en haut) et la barre des boutons
 * (56 px en bas). Si la place manque, *tile_size vaut 0 (rien n'est dessiné).
 */
void ui_board_compute_layout(const Grid *grid, int win_w, int win_h,
                             SDL_FRect *rect, float *tile_size)
{
    /*Vérification des pointeurs
     * Pour éviter un accès mémoire invalide ce qui pourrait provoquer un crash du programme
     */
    if (rect == NULL || tile_size == NULL) {
        return;
    }
   /*Initialisation des résultats
    * si le calcul est impossible, rien ne sera dessiné */
    rect->x = 0.0f;
    rect->y = 0.0f;
    rect->w = 0.0f;
    rect->h = 0.0f;
    *tile_size = 0.0f;

    /*Vérification de la grille
    * on verifie les rows et les cols parce qu on va effectuer des divisions par ces valeurs plus loin */
    if (grid == NULL || grid->rows <= 0 || grid->cols <= 0) {
        return;
    }
/*Calcul de la zone disponible */
    float avail_w = (float)win_w;
    float avail_h = (float)win_h - BOARD_TOP_MARGIN - BOARD_BOTTOM_MARGIN;
    if (avail_w <= 0.0f || avail_h <= 0.0f) {
        return;   /* fenêtre trop petite */
    }
    /*Calcul de la taille maximale d'une case */
    float tile_w = avail_w / (float)grid->cols;
    float tile_h = avail_h / (float)grid->rows;
    float tile = SDL_floorf(tile_w < tile_h ? tile_w : tile_h);
    if (tile < 1.0f) {
        return;
    }
   /*Calcul des dimensions du plateau */
    rect->w = tile * (float)grid->cols;
    rect->h = tile * (float)grid->rows;
    /*Centrage horizontal et vertical */
    rect->x = SDL_floorf((avail_w - rect->w) / 2.0f);
    rect->y = BOARD_TOP_MARGIN + SDL_floorf((avail_h - rect->h) / 2.0f);
    *tile_size = tile;
}

/* Choisit la texture du joueur selon sa direction (DIR_NONE : sprite par défaut) */
/*
 * Paramètres : a les ressources chargées, dir la dernière direction du joueur.
 * Retour : la texture à dessiner (jamais NULL si assets_init a réussi).
 */

static SDL_Texture *player_texture(const Assets *a, Directions dir)
{
    switch (dir) {
        case UP:    return a->tex_player_up;
        case DOWN:  return a->tex_player_down;
        case LEFT:  return a->tex_player_left;
        case RIGHT: return a->tex_player_right;
        default:    return a->tex_player_default;
    }
}

/* Dessine une texture dans une case carrée (ne fait rien si la texture est NULL) */
/*
 * (x, y) est le coin haut gauche de la case, size sa largeur en pixels.
 */
static void draw_tile(SDL_Renderer *r, SDL_Texture *tex, float x, float y, float size)
{
    if (tex == NULL) {
        return; }
    SDL_FRect dst = { x, y, size, size };
    SDL_RenderTexture(r, tex, NULL, &dst);
}

/* Surligne la case voisine du joueur dans la direction conseillée (le Hint) */
/*
 * La case est calculée à partir de la position du joueur et de s->hint_dir ;
 * rien n'est dessiné si aucun indice n'est actif (DIR_NONE).
 */
static void draw_hint(SDL_Renderer *r, const Game_State *s,
                      const SDL_FRect *area, float tile)
{
    /* Récupération de la position du joueur */
    int row = s->player_position.row;
    int col = s->player_position.col;

    /* Détermination de la case à mettre en évidence */
    switch (s->hint_dir) {
        case UP:    row--; break; /*On diminue la ligne de 1 pour aller vers le haut.*/
        case DOWN:  row++; break; /*On augmente la ligne de 1 pour aller vers le bas. */
        case LEFT:  col--; break; /*On diminue la colonne de 1 pour aller vers la gauche.*/
        case RIGHT: col++; break; /*On augmente la colonne de 1 pour aller vers la droite.*/
        default:    return; /*Si aucune direction valide n'est disponible on quitte directement la fonction.*/
    }
   /*Vérification des limites du plateau*/
    if (row < 0 || row >= s->grid->rows || col < 0 || col >= s->grid->cols) {
        return;
    }
   /*Calcul de la position graphique de la case*/
    SDL_FRect cell = { area->x + (float)col * tile, area->y + (float)row * tile,
                       tile, tile };

    /* Gestion de la transparence */
    SDL_BlendMode old_mode;
    SDL_GetRenderDrawBlendMode(r, &old_mode);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    SDL_SetRenderDrawColor(r, 255, 230, 0, 110);   /* remplissage jaune translucide */
    SDL_RenderFillRect(r, &cell);
    SDL_SetRenderDrawColor(r, 255, 230, 0, 255);   /* contour jaune opaque */
    SDL_RenderRect(r, &cell);
   /*Restauration de l'ancien mode*/
    SDL_SetRenderDrawBlendMode(r, old_mode);
}

/*
 * Ma Prompt :
 * "Je travaille sur le rendu du plateau de mon Sokoban avec SDL3.
 * Je veux afficher correctement les murs le sol et les cibles,
 * les caisses et le joueur en fonction de sa direction.
 * Je voudrais aussi afficher l indice sans modifier l'état du jeu.
 * Comment organiser le dessin pour que les différents éléments
 * s'affichent correctement les uns au-dessus des autres ?"
 *
 * Ce que j'ai retenu :
 * Il faut d'abord dessiner le sol ou la cible, puis ajouter
 * les caisses et le joueur par-dessus. Le joueur doit utiliser
 * la texture correspondant à sa direction.
 * L'affichage de l'indice se fait également à partir de l'état
 * du jeu, sans modifier celui-ci ni utiliser de variable globale.
 */
/*
 * ui_board_render : dessine tout le plateau de la partie s dans la fenêtre :
 * chaque case avec son fond puis son objet, le joueur orienté, et l'indice.
 * Ne modifie pas l'état du jeu.
 */
void ui_board_render(SDL_Renderer *r, const Assets *a,
                     const Game_State *s, int win_w, int win_h)
{
    /*Vérification des paramètres*/
    if (r == NULL || a == NULL || s == NULL ||
        s->grid == NULL || s->grid->matrice == NULL) {
        return;
    }
   /*Récupération de la grille*/
    const Grid *grid = s->grid;
    /*Calcul du placement*/
    SDL_FRect area;
    float tile;
    ui_board_compute_layout(grid, win_w, win_h, &area, &tile);
    if (tile <= 0.0f) {
        return;
    }
   /*Parcours de toute la grille*/
    for (int row = 0; row < grid->rows; row++) {
        for (int col = 0; col < grid->cols; col++) {
            /*Calcul de la position de chaque case*/
            float x = area.x + (float)col * tile;
            float y = area.y + (float)row * tile;
            /*choisir quoi dessiner*/
            switch (GRID_CELL(grid, row, col)) {
                case WALL:
                    draw_tile(r, a->tex_wall, x, y, tile);
                    break;
                case TARGET:
                    draw_tile(r, a->tex_target, x, y, tile);
                    break;
                case BOX:
                    draw_tile(r, a->tex_floor, x, y, tile);
                    draw_tile(r, a->tex_box, x, y, tile);
                    break;
                case BOX_TARGET:
                    draw_tile(r, a->tex_target, x, y, tile);
                    draw_tile(r, a->tex_box_target, x, y, tile);
                    break;
                case PLAYER:
                    draw_tile(r, a->tex_floor, x, y, tile);
                    draw_tile(r, player_texture(a, s->player_dir), x, y, tile);
                    break;
                case PLAYER_TARGET:
                    draw_tile(r, a->tex_target, x, y, tile);
                    draw_tile(r, player_texture(a, s->player_dir), x, y, tile);
                    break;
                case FLOOR:
                default:
                    draw_tile(r, a->tex_floor, x, y, tile);
                    break;
            }
        }
    }
   /*Affichage de l'indice*/
    draw_hint(r, s, &area, tile);
}

/* Traduit une touche en direction et il retourne 1 si c'est un déplacement. */
/*
 * Flèches ou W A S D (Z Q S D sur un clavier AZERTY, grâce aux scancodes).
 * *dir reçoit la direction quand la fonction renvoie 1.
 */
static int scancode_to_direction(SDL_Scancode sc, Directions *dir)
{
    switch (sc) {
        /*Les touches de déplacement*/
        case SDL_SCANCODE_UP:    case SDL_SCANCODE_W: *dir = UP;    return 1;
        case SDL_SCANCODE_DOWN:  case SDL_SCANCODE_S: *dir = DOWN;  return 1;
        case SDL_SCANCODE_LEFT:  case SDL_SCANCODE_A: *dir = LEFT;  return 1;
        case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: *dir = RIGHT; return 1;
        default: return 0;
    }
}

/*
 * Prompt IA :
 * "Je veux ajouter la gestion du clavier dans mon Sokoban.
 * Il faut que les flèches et WASD permettent de bouger le joueur,
 * U pour annuler, R pour refaire, N pour recommencer,
 * H pour afficher un indice et P ou Échap pour mettre en pause.
 * Je veux aussi que les bons sons soient joués selon le mouvement.
 * Comment je peux faire ça ?"
 *
 * Résultat :
 * L'idée est de récupérer la touche utilisée et d'appeler
 * la bonne fonction du moteur. Les scancodes permettent aussi
 * de gérer les touches sur un clavier AZERTY.
 * Pour les sons, on regarde si le nombre de caisses poussées
 * a changé après le déplacement. Si oui, on joue le son
 * de poussée, sinon celui du déplacement.
 */
/*
 * ui_board_handle_event : traite une touche pendant la partie.
 *   - P / Échap : pause ou reprise ;
 *   - si une caisse est bloquée (LOST) : seuls U (annuler) et N (recommencer) ;
 *   - flèches / WASD : déplacement, avec le son du pas, de la poussée ou du blocage ;
 *   - U Undo, R Redo, N Reset, H Hint (sans répétition si la touche reste appuyée).
 * Toutes les actions passent par les fonctions game_* du moteur.
 */
void ui_board_handle_event(const SDL_Event *e, Game_State *s, AudioBank *audio)
{
    /*Vérification de l'événement*/
    if (e == NULL || s == NULL || e->type != SDL_EVENT_KEY_DOWN) {
        return;
    }
   /*Récupération du Scancode*/
    SDL_Scancode sc = e->key.scancode;
    /*Gestion de la pause*/
    if (sc == SDL_SCANCODE_P || sc == SDL_SCANCODE_ESCAPE) {
        if (!e->key.repeat && (s->status == PLAYING || s->status == PAUSE)) {
            game_pause(s);
        }
        return;
    }

    /* Gestion du statut LOST */
    if (s->status == LOST) {
        if (!e->key.repeat && sc == SDL_SCANCODE_U) {
            game_undo(s);
        } else if (!e->key.repeat && sc == SDL_SCANCODE_N) {
            game_reset(s);
        }
        return;
    }

    /* Vérification de l'état PLAYING
     * Toutes les autres actions n'ont de sens que pendant la partie */
    if (s->status != PLAYING) {
        return;
    }
   /*Gestion des déplacements*/
    Directions dir;
    if (scancode_to_direction(sc, &dir)) {
        /*Détection d'une poussée*/
        int pushes_before = s->pushes;

        if (game_move(s, dir)) {
            ui_audio_play(audio, s->pushes > pushes_before ? SFX_PUSH : SFX_STEP);
        } else {
            ui_audio_play(audio, SFX_BLOCKED);
        }
        return;
    }
   /*Gestion de la répétition des touches*/
    if (e->key.repeat) {
        return;   /* les actions suivantes ne se répètent pas en maintenant la touche */
    }

    switch (sc) {
        /*Le switch des autres actions*/
        case SDL_SCANCODE_U: game_undo(s);  break;
        case SDL_SCANCODE_R: game_redo(s);  break;
        case SDL_SCANCODE_N: game_reset(s); break;
        case SDL_SCANCODE_H: game_hint(s);  break;
        default: break;
    }
}