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
    grid->box_on_targets = 0;

    grid->cells = malloc(rows * sizeof(Cases *));

    if (grid->cells == NULL) {
        free(grid);
        return NULL;
    }
    for (int i = 0; i < rows; i++) {
        grid->cells[i] = malloc(cols * sizeof(Cases));
        if (grid->cells[i] == NULL) {
            for (int j = 0; j < i; j++) {
                free(grid->cells[j]);
            }

            free(grid->cells);
            free(grid);
            return NULL;
        }
        for (int j = 0; j < cols; j++) {
            grid->cells[i][j] = FLOOR;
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
        free(grid->cells[i]);
    }
    free(grid->cells);
    free(grid);
}

Grid *grid_clone(const Grid *grid)
{
    if (grid == NULL || grid->cells == NULL) {
        return NULL;
    }

    Grid *copy = grid_init(grid->rows, grid->cols);

    if (copy == NULL) {
        return NULL;
    }

    copy->nb_targets = grid->nb_targets;
    copy->box_on_targets = grid->box_on_targets;

    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {
            copy->cells[i][j] = grid->cells[i][j];
        }
    }

    return copy;
}

bool grid_won(const Grid *grid)
{
    if (grid == NULL || grid->cells == NULL ||
        grid->nb_targets <= 0) {
        return false;
    }

    if (grid->box_on_targets != grid->nb_targets) {
        return false;
    }

    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {
            if (grid->cells[i][j] == BOX) {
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

    return grid->cells[row][col] == WALL;
}

bool grid_lost(const Grid *grid)
{
    if (grid == NULL || grid->cells == NULL) {
        return false;
    }

    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {

            if (grid->cells[i][j] != BOX) {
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