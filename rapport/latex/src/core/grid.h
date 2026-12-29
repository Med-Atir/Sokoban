//Ce fichier est écrit purement par : Khouloud NASSEF 

#ifndef GRID_H
#define GRID_H

#include <stdbool.h>

typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT,
    DIR_NONE
} Directions;

typedef enum {
    WALL,
    BOX,
    PLAYER,
    FLOOR,
    TARGET,
    BOX_TARGET,
    PLAYER_TARGET
} Cases;

typedef struct {
    int row;
    int col;
} Position;

typedef struct {
    int rows;
    int cols;
    int nb_targets;
    int box_targets;
    Cases** matrice;
} Grid;

Grid* grid_init(int rows, int cols);
Grid* grid_clone(const Grid* src);
void grid_free(Grid* g);
Position grid_find_player(const Grid* g);
Cases grid_get_case(const Grid* grid, Position pos);

#endif