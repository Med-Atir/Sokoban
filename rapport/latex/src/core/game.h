//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//

#ifndef GAME_H
#define GAME_H
#include "core/grid.h"
#include "core/stack.h"
#include "core/rules.h"
#include "storage/storage.h"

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
    Directions player_dir;
    Directions hint_dir;
}Game_State;

Game_State* game_init(int level);
int game_move(Game_State* game,Directions dir);
int game_undo(Game_State* game);
int game_redo(Game_State* game);
void game_time_update(Game_State* game,double dt);
char* game_get_optimal_chemin(const Game_State* game);
int game_step_play(Game_State* game, const char* moves, int step_idx);
int game_best_save(const Game_State* game);
Directions game_hint(Game_State* game);
int game_reset(Game_State* game);
void game_pause(Game_State* game);
char* game_replay(const Game_State* game);// cette fonction fournit une chaine U L R ...etc pour refaire les mouvements exactes
void game_destroy(Game_State* game);
Score* game_calculate_score(const Game_State* game);
Directions switch_dir(char c);
char switch_str(Directions dir);
#endif