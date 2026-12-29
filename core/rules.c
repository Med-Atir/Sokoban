//Ce fichier est écrit purement par : Khouloud NASSEF 

#include "rules.h"
#include <stdlib.h>
#include <stdbool.h>

/*
 * rules_in_bounds : 1 si la case (row, col) est bien dans la grille, 0 sinon
 * (ou si la grille est NULL). Utilisée avant chaque accès à la matrice.
 */
int rules_in_bounds(const Grid* grid, int row, int col){
    if (grid == NULL || grid->matrice == NULL) {
        return 0;
    }
    if (row < 0 || row >= grid->rows ||
        col < 0 || col >= grid->cols) {
        return 0;
    }
    return 1;
}

/*
 * rules_get_delta : traduit une direction en déplacement sur la grille.
 * UP -> drow = -1, DOWN -> drow = +1, LEFT -> dcol = -1, RIGHT -> dcol = +1.
 * Retour : 1 si la direction est valide, 0 pour DIR_NONE.
 */
static int rules_get_delta(Directions dir, int* drow, int* dcol){
    *drow = 0;
    *dcol = 0;
    switch (dir) {
        case UP:
            *drow = -1;
            break;

        case DOWN:
            *drow = 1;
            break;

        case LEFT:
            *dcol = -1;
            break;

        case RIGHT:
            *dcol = 1;
            break;

        default:
            return 0;
    }

    return 1;
}

/*
 * rules_can_move : vérifie si le joueur placé en pos peut aller dans dir,
 * sans rien modifier. Le coup est possible si la case suivante est du sol ou
 * une cible, ou bien une caisse dont la case derrière est libre (sol ou cible).
 * On ne pousse jamais deux caisses à la fois, et on ne traverse pas un mur.
 * Retour : 1 si le coup est possible, 0 sinon.
 */
int rules_can_move(const Grid* grid, Position pos, Directions dir){
    if (!rules_in_bounds(grid, pos.row, pos.col)) {
        return 0;
    }
    if (grid->matrice[pos.row] == NULL) {
        return 0;
    }
    Cases current = grid->matrice[pos.row][pos.col];
    if (current != PLAYER && current != PLAYER_TARGET) {
        return 0;
    }
    int drow;
    int dcol;
    if (!rules_get_delta(dir, &drow, &dcol)) {
        return 0;
    }
    int next_row = pos.row + drow;
    int next_col = pos.col + dcol;
    if (!rules_in_bounds(grid, next_row, next_col)) {
        return 0;
    }
    if (grid->matrice[next_row] == NULL) {
        return 0;
    }
    Cases next = grid->matrice[next_row][next_col];
    if (next == FLOOR || next == TARGET) {
        return 1;
    }
    if (next == BOX || next == BOX_TARGET) {
        int box_row = next_row + drow;
        int box_col = next_col + dcol;
        if (!rules_in_bounds(grid, box_row, box_col)) {
            return 0;
        }
        if (grid->matrice[box_row] == NULL) {
            return 0;
        }
        Cases destination = grid->matrice[box_row][box_col];
        if (destination == FLOOR || destination == TARGET) {
            return 1;
        }
    }

    return 0;
}

/*
 * rules_move : effectue le déplacement (après avoir vérifié rules_can_move).
 * - Si une caisse est devant, elle avance d'une case : elle devient BOX_TARGET
 *   si elle arrive sur une cible, et box_targets est mis à jour.
 * - Le joueur avance ; son ancienne case redevient sol ou cible.
 * - *player_pos reçoit la nouvelle position, *pushed_box vaut 1 si une caisse
 *   a été poussée (le moteur s'en sert pour l'Undo).
 * Retour : 1 si le joueur a bougé, 0 sinon.
 */
int rules_move(Grid* grid, Position* player_pos,Directions dir, int* pushed_box){
    if (pushed_box != NULL) {
        *pushed_box = 0;
    }
    if (grid == NULL || player_pos == NULL ||
        pushed_box == NULL) {
        return 0;
    }
    if (!rules_can_move(grid, *player_pos, dir)) {
        return 0;
    }
    int drow;
    int dcol;

    if (!rules_get_delta(dir, &drow, &dcol)) {
        return 0;
    }
    int old_row = player_pos->row;
    int old_col = player_pos->col;
    int next_row = old_row + drow;
    int next_col = old_col + dcol;

    Cases current = grid->matrice[old_row][old_col];
    Cases next = grid->matrice[next_row][next_col];

    if (next == BOX || next == BOX_TARGET) {

        int box_row = next_row + drow;
        int box_col = next_col + dcol;

        Cases destination = grid->matrice[box_row][box_col];

        if (destination == TARGET) {
            grid->matrice[box_row][box_col] = BOX_TARGET;
            grid->box_targets++;
        } else {
            grid->matrice[box_row][box_col] = BOX;
        }
        if (next == BOX_TARGET) {
            grid->box_targets--;
        }
        if (next == BOX_TARGET) {
            grid->matrice[next_row][next_col] = PLAYER_TARGET;
        } else {
            grid->matrice[next_row][next_col] = PLAYER;
        }

        *pushed_box = 1;
    }

    else if (next == FLOOR || next == TARGET) {

        if (next == TARGET) {
            grid->matrice[next_row][next_col] = PLAYER_TARGET;
        } else {
            grid->matrice[next_row][next_col] = PLAYER;
        }
    }
    if (current == PLAYER_TARGET) {
        grid->matrice[old_row][old_col] = TARGET;
    } else {
        grid->matrice[old_row][old_col] = FLOOR;
    }

    player_pos->row = next_row;
    player_pos->col = next_col;

    return 1;
}

/*
 * rules_apply_sequence : joue une suite de coups écrite en lettres
 * (U haut, D bas, L gauche, R droite), par exemple "LUDRRU".
 * Retour : 1 si tous les coups ont été joués, 0 dès qu'un coup est impossible
 * ou qu'une lettre est inconnue.
 */
int rules_apply_sequence(Grid* grid, Position* player_pos,const char* moves){
    if (grid == NULL || player_pos == NULL || moves == NULL) {
        return 0;
    }
    for (int i = 0; moves[i] != '\0'; i++) {

        Directions dir;

        switch (moves[i]) {
            case 'U':
                dir = UP;
                break;

            case 'D':
                dir = DOWN;
                break;

            case 'L':
                dir = LEFT;
                break;

            case 'R':
                dir = RIGHT;
                break;

            default:
                return 0;
        }

        int pushed_box;

        if (!rules_move(grid, player_pos, dir, &pushed_box)) {
            return 0;
        }
    }

    return 1;
}

/*
 * rules_won : 1 si le niveau est gagné, c'est-à-dire si toutes les cibles
 * portent une caisse (box_targets == nb_targets) et qu'il ne reste aucune
 * caisse hors cible. 0 sinon.
 */
int rules_won(const Grid* grid){
    if (grid == NULL || grid->matrice == NULL ||
        grid->nb_targets <= 0) {
        return 0;
    }
    if (grid->box_targets != grid->nb_targets) {
        return 0;
    }
    for (int i = 0; i < grid->rows; i++) {
        if (grid->matrice[i] == NULL) {
            return 0;
        }
        for (int j = 0; j < grid->cols; j++) {
            if (grid->matrice[i][j] == BOX) {
                return 0;
            }
        }
    }

    return 1;
}

/* Correction : Claude (Claude Code) - blocage le long d'un mur.
 * La caisse touche un mur du cote (wrow, wcol). Elle ne peut plus que glisser le long de ce mur.
 * Si tout le couloir (ferme par des murs aux deux bouts) a ce mur sans ouverture et ne contient
 * aucune cible, la caisse ne pourra jamais atteindre une cible. */
/*
 * rules_is_wall : 1 si la case est un mur ou se trouve hors de la grille.
 */
static int rules_is_wall(const Grid* grid, int row, int col)
{
    return !rules_in_bounds(grid, row, col) || grid->matrice[row][col] == WALL;
}

/*
 * rules_dead_along_wall : 1 si la caisse en (row, col), collée au mur situé du
 * côté (wrow, wcol), ne pourra plus jamais atteindre une cible.
 * On parcourt le couloir le long du mur dans les deux sens jusqu'aux murs du
 * bout : s'il y a une cible ou une ouverture dans le mur, la caisse n'est pas
 * perdue (renvoie 0).
 */
static int rules_dead_along_wall(const Grid* grid, int row, int col, int wrow, int wcol)
{
    if (!rules_is_wall(grid, row + wrow, col + wcol)) {
        return 0;
    }
    int srow = wcol;   /* direction le long du mur */
    int scol = wrow;
    for (int sens = -1; sens <= 1; sens += 2) {
        int r = row;
        int c = col;
        while (!rules_is_wall(grid, r, c)) {
            Cases cell = grid->matrice[r][c];
            if (cell == TARGET || cell == BOX_TARGET || cell == PLAYER_TARGET) {
                return 0;   /* une cible dans le couloir */
            }
            if (!rules_is_wall(grid, r + wrow, c + wcol)) {
                return 0;   /* ouverture : la caisse peut quitter le mur */
            }
            r += sens * srow;
            c += sens * scol;
        }
    }
    return 1;
}

/*
 * rules_lost : 1 si au moins une caisse hors cible est bloquée pour toujours,
 * donc si la partie ne peut plus être gagnée.
 * Deux cas sont détectés :
 *   - la caisse est dans un coin (un mur en haut ou en bas ET à gauche ou à droite) ;
 *   - la caisse est collée à un mur sans issue et sans cible (rules_dead_along_wall).
 * Le moteur passe alors le statut à LOST, et le solveur ignore ces positions.
 */
int rules_lost(const Grid* grid)
{
    if (grid == NULL || grid->matrice == NULL) {
        return 0;
    }
    for (int i = 0; i < grid->rows; i++) {
        if (grid->matrice[i] == NULL) {
            return 0;
        }
        for (int j = 0; j < grid->cols; j++) {
            if (grid->matrice[i][j] != BOX) {
                continue;
            }

            int up = !rules_in_bounds(grid, i - 1, j) ||
                     grid->matrice[i - 1][j] == WALL;

            int down = !rules_in_bounds(grid, i + 1, j) ||
                       grid->matrice[i + 1][j] == WALL;

            int left = !rules_in_bounds(grid, i, j - 1) ||
                       grid->matrice[i][j - 1] == WALL;

            int right = !rules_in_bounds(grid, i, j + 1) ||
                        grid->matrice[i][j + 1] == WALL;

            if (up && (left || right)) {
                return 1;
            }
            if (down && (left || right)) {
                return 1;
            }
            if (rules_dead_along_wall(grid, i, j, -1, 0) || /* Correction : Claude (Claude Code) */
                rules_dead_along_wall(grid, i, j, 1, 0) ||
                rules_dead_along_wall(grid, i, j, 0, -1) ||
                rules_dead_along_wall(grid, i, j, 0, 1)) {
                return 1;
            }
        }
    }

    return 0;
}