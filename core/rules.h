//Ce fichier est écrit purement par : Khouloud NASSEF 

#ifndef RULES_H
#define RULES_H
#include "core/grid.h"

int rules_in_bounds(const Grid* grid, int row, int col);
int rules_can_move(const Grid* grid, Position pos, Directions dir);
int rules_move(Grid* grid, Position* player_pos, Directions dir, int* pushed_box);
int rules_apply_sequence(Grid* grid, Position* player_pos, const char* moves);
int rules_won(const Grid* grid);
int rules_lost(const Grid* grid);

#endif