//Ce fichier est écrit purement par : Khouloud NASSEF 

#include "grid.h"
#include <stdlib.h>
#include <stdbool.h>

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

bool grid_won(const Grid *grid)
{
    if (grid == NULL || grid->matrice == NULL ||
        grid->nb_targets <= 0) {
        return false;
    }

    if (grid->box_targets != grid->nb_targets) {
        return false;
    }

    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {
            if (grid->matrice[i][j] == BOX) {
                return false;
            }
        }
    }

    return true;
}

static bool is_blocked(const Grid *grid, int row, int col)
{
    if (row < 0 || row >= grid->rows ||
        col < 0 || col >= grid->cols) {
        return true;
    }

    return grid->matrice[row][col] == WALL;
}

bool grid_lost(const Grid *grid)
{
    if (grid == NULL || grid->matrice == NULL) {
        return false;
    }

    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {

            if (grid->matrice[i][j] != BOX) {
                continue;
            }

            bool up = is_blocked(grid, i - 1, j);
            bool down = is_blocked(grid, i + 1, j);
            bool left = is_blocked(grid, i, j - 1);
            bool right = is_blocked(grid, i, j + 1);

            if (up && (left || right)) {
                return true;
            }

            if (down && (left || right)) {
                return true;
            }
        }
    }

    return false;
}  