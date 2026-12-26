//Ce fichier est écrit purement par : Khouloud NASSEF 

#include "grid.h"
#include <stdlib.h>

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

Cases grid_get_case(const Grid* grid, Position pos){
    if (grid == NULL || grid->matrice == NULL)
        return WALL;
    if (pos.row < 0 || pos.row >= grid->rows ||
        pos.col < 0 || pos.col >= grid->cols)
        return WALL;

    return grid->matrice[pos.row][pos.col];
}
