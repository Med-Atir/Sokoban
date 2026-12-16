//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//

#ifndef GAME_H
#define GAME_H
#include "core/grid.h"

typedef struct {
    int x;
    int y;
}Position;

typedef enum {
    PLAYING,
    PAUSE,
    WON,
    LOST
}GameStatus;

typedef struct {
    int game_id;
    int profile_id;
    int level;
    int undo_remaining;
    int hint_remaining;
    int steps;
    int pushes;
    double time;
    Grid grid;
    Position player_position;
    GameStatus status;
};


#endif