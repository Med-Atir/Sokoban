//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//
#include "core/game.h"
#include "core/rules.h"
#include "storage/storage.h"
#include <stddef.h>
#include <stdlib.h>

Game_State* game_init(int level) {
    Game_State* game = (Game_State*)malloc(sizeof(Game_State));
    if (game != NULL) {
        game->grid = storage_load_level(level);
        if (game->grid == NULL) {
            free(game);
            return NULL;
        }
        game->level = level;
        game->hint_dir = DIR_NONE;
        game->player_dir = DIR_NONE;
        game->hint_remaining = 1;
        game->undo_remaining = 3;
        game->pushes = 0;
        game->steps = 0;
        game->time = 0.0;
        game->status = PLAYING;
        game->player_position = grid_find_player(game->grid);
        game->redo_pile = pile_init();
        game->undo_pile = pile_init();
        if (game->player_position.col == -1 || game->player_position.col == -1 || game->undo_pile == NULL || game->redo_pile == NULL ) {
            game_destroy(game);
            return NULL;
        }
    }
    return game;
}
int game_move(Game_State* game,Directions dir) {
    if (game == NULL || dir == DIR_NONE || game->status != PLAYING || !rules_can_move(game->grid,game->player_position,dir)) {
        return 0;
    }
    int pushed_box = 0;
    game->player_dir = dir;
    game->steps++;
    Position old = game->player_position;
    rules_move(game->grid,&game->player_position,dir,&pushed_box);
    empiler(game->undo_pile,dir,old,pushed_box == 1);
    pile_clear(game->redo_pile);
    if (pushed_box == 1)
        game->pushes++;
    game->hint_dir = DIR_NONE;
    if (rules_won(game->grid))
        game->status = WON;
    else if (rules_lost(game->grid))
        game->status = LOST;
    return 1;
}
int game_undo(Game_State* game) {

}
int game_redo(Game_State* game) {

}
Directions game_hint(Game_State* game) {

}
int game_reset(Game_State* game) {

}
void game_pause(Game_State* game) {

}
char* game_replay(const Game_State* game) {// cette fonction fournit une chaine U L R ...etc pour refaire les mouvements exactes

}
void game_destroy(Game_State* game) {

}
void game_time_update(Game_State* game,double dt) {

}
char* game_get_optimal_chemin(const Game_State* game) {

}
int game_step_play(Game_State* state, const char* moves, int step_idx) {

}
int game_best_save(const Game_State* game) {

}