
#ifndef RULES_H
#define RULES_H
#include "core/grid.h"

int rules_in_bounds(const Grid* g, int row, int col);
int rules_can_move(const Grid* g, Position pos, Directions dir);
int rules_move(Grid* g, Position* player_pos, Directions dir, int* pushed_box);
int rules_apply_sequence(Grid* g, Position* player_pos, const char* moves);
int rules_won(const Grid* g);
int rules_lost(const Grid* g);

#endif