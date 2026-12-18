//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//
#include "core/game.h"
#include "core/rules.h"
#include "storage/storage.h"
#include <stddef.h>
#include <stdlib.h>

static Directions dir_reverse(Directions dir) {
    Directions rev = DIR_NONE;
    if (dir == LEFT)
        rev = RIGHT;
    else if (dir == RIGHT)
        rev = LEFT;
    else if (dir == UP)
        rev = DOWN;
    else if (dir == DOWN)
        rev = UP;
   return rev;
}
static Position one_step(Position pos,Directions dir) {
    if (dir == LEFT)
        pos.col--;
    else if (dir == RIGHT)
        pos.col++;
    else if (dir == UP)
        pos.row--;
    else if (dir == DOWN)
        pos.row++;
    return pos;
}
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
    if (game == NULL || game->status != PLAYING || pile_vide(game->undo_pile)) {
        return 0;
    }
    Position old = game->undo_pile->pile->pos;
    Position current = game->player_position;
    Position box;
    box.row = -1;
    box.col = -1;
    game->steps--;
    if (game->grid->matrice[old.row][old.col] == FLOOR)
        game->grid->matrice[old.row][old.col] == PLAYER;
    else if (game->grid->matrice[old.row][old.col] == TARGET)
        game->grid->matrice[old.row][old.col] == PLAYER_TARGET;

    if (game->undo_pile->pile->pushed_box == 0) {
        if (game->grid->matrice[current.row][current.col] == PLAYER_TARGET)
            game->grid->matrice[current.row][current.col] == TARGET;
        else if (game->grid->matrice[current.row][current.col] == PLAYER)
            game->grid->matrice[current.row][current.col] == FLOOR;
    }
    else if (game->undo_pile->pile->pushed_box == 1) {
        box = one_step(current,game->undo_pile->pile->dir);
        game->pushes--;
        if (game->grid->matrice[current.row][current.col] == PLAYER_TARGET) {
            game->grid->matrice[current.row][current.col] == BOX_TARGET;
            game->grid->box_targets++;
        }
        else if (game->grid->matrice[current.row][current.col] == PLAYER)
            game->grid->matrice[current.row][current.col] == BOX;

        if (game->grid->matrice[box.row][box.col] == BOX_TARGET) {
            game->grid->matrice[box.row][box.col] == TARGET;
            game->grid->box_targets--;
        }
        else if (game->grid->matrice[box.row][box.col] == BOX)
            game->grid->matrice[box.row][box.col] == FLOOR;
    }
    empiler(game->redo_pile,game->undo_pile->pile->dir,game->undo_pile->pile->pos,game->undo_pile->pile->pushed_box);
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