/*
 * Fichier réalisé par Saoussan Lhawa.
 * Déclaration des structures et des fonctions du module Storage.
 */
#ifndef STORAGE_H
#define STORAGE_H
#include "core/grid.h"

typedef struct {
    int level_id;
    int best_steps;
    int best_pushes;
    double best_time;
    char* replay_moves;
    int value;
}Score;

int storage_count_levels(void);
Grid* storage_load_level(int level_id);
int storage_load_score(int level_id, Score *score);
int storage_save_score(const Score *score);
void storage_free_score(Score *score);

#endif
