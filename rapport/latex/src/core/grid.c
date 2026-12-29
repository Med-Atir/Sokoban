//Ce fichier est écrit purement par : Khouloud NASSEF 

#include "grid.h"
#include <stdlib.h>

/*
 * grid_init : crée une grille vide de rows lignes et cols colonnes.
 * La matrice est un tableau de pointeurs vers des lignes, chaque ligne est
 * un tableau de Cases. Toutes les cases sont mises à FLOOR (sol) et les
 * compteurs de cibles à 0.
 * Retour : la grille, ou NULL si les dimensions sont invalides ou si une
 * allocation échoue (dans ce cas tout ce qui a déjà été alloué est libéré).
 */
Grid *grid_init(int rows, int cols)
{
    if (rows <= 0 || cols <= 0) {
        return NULL;
    }

    Grid *grid = malloc(sizeof(Grid));

    if (grid == NULL) {
        return NULL;
    }

    grid->rows = rows;
    grid->cols = cols;
    grid->nb_targets = 0;
    grid->box_targets = 0;

    grid->matrice = malloc(rows * sizeof(Cases *));

    if (grid->matrice == NULL) {
        free(grid);
        return NULL;
    }
    for (int i = 0; i < rows; i++) {
        grid->matrice[i] = malloc(cols * sizeof(Cases));
        if (grid->matrice[i] == NULL) {
            for (int j = 0; j < i; j++) {
                free(grid->matrice[j]);
            }

            free(grid->matrice);
            free(grid);
            return NULL;
        }
        for (int j = 0; j < cols; j++) {
            grid->matrice[i][j] = FLOOR;
        }
    }

    return grid;
}

/*
 * grid_free : libère chaque ligne, puis le tableau des lignes, puis la grille.
 * Accepte NULL (ne fait rien).
 */
void grid_free(Grid *grid)
{
    if (grid == NULL) {
        return;
    }
    for (int i = 0; i < grid->rows; i++) {
        free(grid->matrice[i]);
    }
    free(grid->matrice);
    free(grid);
}

/*
 * grid_clone : crée une copie indépendante de la grille (nouvelle mémoire),
 * avec les mêmes cases et les mêmes compteurs de cibles.
 * Le solveur BFS l'utilise pour essayer un coup sans modifier la vraie grille.
 * Retour : la copie (à libérer avec grid_free), ou NULL en cas d'erreur.
 */
Grid *grid_clone(const Grid *grid)
{
    if (grid == NULL || grid->matrice == NULL) {
        return NULL;
    }

    Grid *copy = grid_init(grid->rows, grid->cols);

    if (copy == NULL) {
        return NULL;
    }

    copy->nb_targets = grid->nb_targets;
    copy->box_targets = grid->box_targets;

    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {
            copy->matrice[i][j] = grid->matrice[i][j];
        }
    }

    return copy;
}

/*
 * grid_find_player : parcourt la grille et renvoie la position du joueur
 * (case PLAYER ou PLAYER_TARGET).
 * Retour : {-1, -1} si la grille est NULL ou s'il n'y a pas de joueur.
 */
Position grid_find_player(const Grid* grid){
    Position pos = {-1, -1};

    if (grid == NULL || grid->matrice == NULL)
        return pos;
    for (int i = 0; i < grid->rows; i++){
        for (int j = 0; j < grid->cols; j++){
            if (grid->matrice[i][j] == PLAYER || grid->matrice[i][j] == PLAYER_TARGET){
                pos.row = i;
                pos.col = j;
                return pos;
            }
        }
    }

    return pos;
}

/*
 * grid_get_case : renvoie le contenu de la case pos.
 * Une position en dehors de la grille est considérée comme un mur (WALL) :
 * ainsi l'appelant n'a jamais besoin de vérifier les bords lui-même.
 */
Cases grid_get_case(const Grid* grid, Position pos){
    if (grid == NULL || grid->matrice == NULL)
        return WALL;
    if (pos.row < 0 || pos.row >= grid->rows ||
        pos.col < 0 || pos.col >= grid->cols)
        return WALL;

    return grid->matrice[pos.row][pos.col];
}
