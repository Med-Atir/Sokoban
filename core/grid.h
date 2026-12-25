//Ce fichier est écrit purement par : Khouloud NASSEF 

#ifndef GRID_H
#define GRID_H

#include <stdbool.h>

typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT,
    DIR_NONE,
}Directions;

typedef enum {
    WALL,
    BOX,
    PLAYER,
    FLOOR,
    TARGET,
    BOX_TARGET,
    PLAYER_TARGET
}Cases;

typedef struct {
    int row;
    int col;
}Position;

typedef struct{
    int rows;
    int cols;
    int nb_targets;
    int box_on_targets;
    Cases** cells;
}Grid;


Grid *grid_init(int rows,int cols);
void grid_free(Grid *grid);
bool grid_lost(const Grid *grid);
Grid *grid_clone(const Grid *grid);
bool grid_won(const Grid *grid);

#endif