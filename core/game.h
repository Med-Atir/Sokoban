//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//

#ifndef GAME_H
#define GAME_H
#include "core/grid.h"
#include "core/stack.h"

typedef enum {
    PLAYING,
    PAUSE,
    WON,
    LOST
}GameStatus;

typedef struct {
    int level;
    int undo_remaining;
    int hint_remaining;
    int steps;
    int pushes;
    double time;
    Grid* grid;
    Position player_position;
    GameStatus status;
    Pile redo_pile;
    Pile undo_pile;
}Game_State;

Game_State* game_init(int level);
int game_move(Game_State* game,Directions dir);
int game_undo(Game_State* game);
int game_redo(Game_State* game);
Directions game_hint(Game_State* game);
int game_reset(Game_State* game);
void game_pause(Game_State* game);
char* game_replay(const Game_State* game);// cette fonction fournit une chaine U L R ...etc pour refaire les mouvements exactes
void game_destroy(Game_State* game);

#endif