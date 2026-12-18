


#ifndef GRID_H
#define GRID_H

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
    int box_targets;
    Cases** matrice;
}Grid;

Grid* grid_init(int rows,int cols);
Grid* grid_clone(const Grid*);
void grid_free(Grid*);
Position grid_find_player(const Grid*);
Cases grid_get_case(const Grid*,Position p);

#endif