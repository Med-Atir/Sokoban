//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//
#include <stddef.h>
#include <stdlib.h>
#include "core/game.h"
#include "core/bfs.h"
#include <string.h>

// static Directions dir_reverse(Directions dir) {
//     Directions rev = DIR_NONE;
//     if (dir == LEFT)
//         rev = RIGHT;
//     else if (dir == RIGHT)
//         rev = LEFT;
//     else if (dir == UP)
//         rev = DOWN;
//     else if (dir == DOWN)
//         rev = UP;
//    return rev;
// }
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
        game->undo_remaining = 5;
        game->pushes = 0;
        game->steps = 0;
        game->time = 0.0;
        game->status = PLAYING;
        game->player_position = grid_find_player(game->grid);
        game->redo_pile = pile_init();
        game->undo_pile = pile_init();
        if (game->player_position.row == -1 || game->player_position.col == -1 || game->undo_pile == NULL || game->redo_pile == NULL ) {
            game_destroy(game);
            return NULL;
        }
    }
    return game;
}
int game_move(Game_State* game,Directions dir) {
    if (game == NULL || game->grid == NULL || dir == DIR_NONE || game->status != PLAYING || !rules_can_move(game->grid,game->player_position,dir)) {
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
    if (game == NULL || game->status == PAUSE || game->grid == NULL || game->undo_remaining <= 0 || game->status == WON || pile_vide(game->undo_pile)) {
        return 0;
    }
    Position old = game->undo_pile->pile->pos;
    Position current = game->player_position;
    Position box;
    box.row = -1;
    box.col = -1;
    game->steps--;
    if (game->grid->matrice[old.row][old.col] == FLOOR)
        game->grid->matrice[old.row][old.col] = PLAYER;
    else if (game->grid->matrice[old.row][old.col] == TARGET)
        game->grid->matrice[old.row][old.col] = PLAYER_TARGET;

    if (game->undo_pile->pile->pushed_box == 0) {
        if (game->grid->matrice[current.row][current.col] == PLAYER_TARGET)
            game->grid->matrice[current.row][current.col] = TARGET;
        else if (game->grid->matrice[current.row][current.col] == PLAYER)
            game->grid->matrice[current.row][current.col] = FLOOR;
    }
    else if (game->undo_pile->pile->pushed_box == 1) {
        box = one_step(current,game->undo_pile->pile->dir);
        game->pushes--;
        if (game->grid->matrice[current.row][current.col] == PLAYER_TARGET) {
            game->grid->matrice[current.row][current.col] = BOX_TARGET;
            game->grid->box_targets++;
        }
        else if (game->grid->matrice[current.row][current.col] == PLAYER)
            game->grid->matrice[current.row][current.col] = BOX;

        if (game->grid->matrice[box.row][box.col] == BOX_TARGET) {
            game->grid->matrice[box.row][box.col] = TARGET;
            game->grid->box_targets--;
        }
        else if (game->grid->matrice[box.row][box.col] == BOX)
            game->grid->matrice[box.row][box.col] = FLOOR;
    }
    empiler(game->redo_pile,game->undo_pile->pile->dir,game->undo_pile->pile->pos,game->undo_pile->pile->pushed_box);
    game->player_dir = game->undo_pile->pile->dir;
    depiler(game->undo_pile);
    game->player_position = old;
    game->status = PLAYING;
    game->hint_dir = DIR_NONE;
    game->undo_remaining--;
    return 1;
}
int game_redo(Game_State* game) {
    if (game == NULL || game->grid == NULL || game->status != PLAYING || pile_vide(game->redo_pile) || !rules_can_move(game->grid,game->player_position,game->redo_pile->pile->dir)){
        return 0;
    }
    int pushed_box = 0;
    game->player_dir = game->redo_pile->pile->dir;
    game->steps++;
    Position old = game->player_position;
    rules_move(game->grid,&game->player_position,game->player_dir,&pushed_box);
    empiler(game->undo_pile,game->player_dir,old,pushed_box == 1);
    depiler(game->redo_pile);
    if (pushed_box == 1)
        game->pushes++;
    game->hint_dir = DIR_NONE;
    if (rules_won(game->grid))
        game->status = WON;
    else if (rules_lost(game->grid))
        game->status = LOST;
    return 1;
}
Directions switch_dir(char c) {
    Directions dir;
    switch (c) {
        case 'U':
            dir = UP;
            break;
        case 'D':
            dir = DOWN;
            break;
        case 'L':
            dir = LEFT;
            break;
        case 'R':
            dir = RIGHT;
            break;
        default:
            dir = DIR_NONE;
            break;
    }
    return dir;
}
Directions game_hint(Game_State* game) {
    if (game == NULL || game->status != PLAYING || game->grid == NULL || game->hint_remaining <= 0) {
        return DIR_NONE;
    }
    game->hint_dir = bfs_hint(game->grid);
    if (game->hint_dir != DIR_NONE)
        game->hint_remaining--;
    return game->hint_dir;
}
int game_reset(Game_State* game) {
    if (game == NULL)
        return 0;
    Grid* new_grid = storage_load_level(game->level);
    if (new_grid == NULL) {
        return 0;
    }
    grid_free(game->grid);
    game->grid = new_grid;
    pile_clear(game->undo_pile);
    pile_clear(game->redo_pile);
    game->hint_dir = DIR_NONE;
    game->player_dir = DIR_NONE;
    game->hint_remaining = 1;
    game->undo_remaining = 5;
    game->pushes = 0;
    game->steps = 0;
    game->time = 0.0;
    game->status = PLAYING;
    game->player_position = grid_find_player(game->grid);
    return 1;
}
void game_pause(Game_State* game) {
    if (game == NULL)
        return;
    if (game->status == PAUSE)
        game->status = PLAYING;
    else if (game->status == PLAYING)
        game->status = PAUSE;
}
char* game_replay(const Game_State* game) {// cette fonction fournit une chaine U L R ...etc pour refaire les mouvements exactes
    if (game == NULL || game->undo_pile == NULL) // Correction : Claude (Claude Code) - plus besoin de WON : le bouton Replay marche en cours de partie
        return NULL;
    return to_string(game->undo_pile);
}
void game_destroy(Game_State* game) {
    if (game != NULL) {
        grid_free(game->grid);
        pile_destroy(game->undo_pile);
        pile_destroy(game->redo_pile);
        free(game);
    }
}
void game_time_update(Game_State* game,double dt) {
    if (game == NULL || game->status != PLAYING || dt <=0)
        return;
    game->time+=dt;
}
char* game_get_optimal_chemin(const Game_State* game) {
    if (game == NULL || game->status != WON)
        return NULL;
    Game_State* tmp = game_init(game->level);
    if (tmp == NULL) return NULL;
    char* op = optimal(tmp->grid);
    game_destroy(tmp);
    return op;
}
int game_step_play(Game_State* game, const char* moves, int step_idx) { // step_idx is the number of the current step
    if (game == NULL || moves == NULL || step_idx < 0 || step_idx >= (int)strlen(moves))
        return 0;
    Directions dir = switch_dir(moves[step_idx]);
    if (dir == DIR_NONE)
        return 0;
    return game_move(game,dir);
}
int game_best_save(const Game_State* game) {
    if (game == NULL || game->status != WON)
        return 0;
    Score top = {0};
    Score* current = game_calculate_score(game);
    if (current == NULL)
        return 0;
    if (storage_load_score(game->level,&top)) {
        if (current->value > top.value) {
            storage_save_score(current);
            free(top.replay_moves);
            free(current->replay_moves);
            free(current);
            return 1;
        }
        else {
            free(top.replay_moves);
            free(current->replay_moves);
            free(current);
            return 0;
        }
    }
    storage_save_score(current);
    free(current->replay_moves);
    free(current);
    return 1;
}
Score* game_calculate_score(const Game_State* game) {
    if (game == NULL || game->status != WON)
        return NULL;
    Score* score = (Score*)malloc(sizeof(Score));
    if (score == NULL)
        return NULL;
    int base = 1000;
    int step_minus = game->steps*2;
    int push_minus = game->pushes*3;
    int time_minus = (int)game->time;
    int hint_minus = 1 - game->hint_remaining;
    int undo_minus = 5 - game->undo_remaining;
    if (hint_minus < 0) (hint_minus = 0);
    if (undo_minus < 0) (undo_minus = 0);
   hint_minus *= 100;
   undo_minus *= 30;
    int val = base - step_minus - push_minus - time_minus - hint_minus - undo_minus;
    if (val < 50)
        val = 50;
    score->best_pushes = game->pushes;
    score->best_steps = game->steps;
    score->best_time = game->time;
    score->level_id = game->level;
    score->replay_moves = game_replay(game);
    score->value = val;
    return score;
}
char switch_str(Directions dir) {
    char c;
    switch (dir) {
        case UP:
            c = 'U';
            break;
        case DOWN:
            c = 'D';
            break;
        case LEFT:
            c = 'L';
            break;
        case RIGHT:
            c = 'R';
            break;
        default:
            c = 'N';
            break;
    }
    return c;
}