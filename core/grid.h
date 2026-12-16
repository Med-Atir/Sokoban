


#ifndef _GRID_H_
#define _GRID_H_

typedef struct{
}Grid;
typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT,
    DIR_NONE,
}Directions;

typedef struct {
    int x;
    int y;
}Position;
#endif _GRID_H_