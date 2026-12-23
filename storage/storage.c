#include "storage/storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCORES_FILE "data/scores.txt"
#define TEMP_FILE   "data/scores.tmp"
#define LINE_SIZE   5000

/* Format d'une ligne : level_id steps pushes time value replay */

/* Compter les niveaux disponibles */
int storage_count_levels(void)
{
    int count = 0;
    char filename[100];
    FILE *file;

    while (1)
    {
        snprintf(filename, sizeof(filename),
                 "assets/levels/level_%02d.txt", count + 1);

        file = fopen(filename, "r");

        if (file == NULL)
            break;

        fclose(file);
        count++;
    }

    return count;
}

/* Charger un niveau depuis un fichier */
Grid *storage_load_level(int level_id)
{
    char filename[100];
    char line[1024];
    FILE *file;
    Grid *grid;
    int rows = 0;
    int cols = 0;
    int length;
    int i, j;

    if (level_id <= 0)
        return NULL;

    snprintf(filename, sizeof(filename),
             "assets/levels/level_%02d.txt", level_id);

    file = fopen(filename, "r");

    if (file == NULL)
        return NULL;

    /* Première lecture : déterminer les dimensions */
    while (fgets(line, sizeof(line), file) != NULL)
    {
        length = (int)strcspn(line, "\r\n");

        if (length > cols)
            cols = length;

        rows++;
    }

    if (rows == 0 || cols == 0)
    {
        fclose(file);
        return NULL;
    }

    rewind(file);

    /* Créer la grille avec la fonction de Kholoud */
    grid = grid_init(rows, cols);

    if (grid == NULL)
    {
        fclose(file);
        return NULL;
    }

    grid->nb_targets = 0;
    grid->box_targets = 0;

    /* Initialiser toutes les cases comme sol */
    for (i = 0; i < rows; i++)
    {
        for (j = 0; j < cols; j++)
        {
            grid->matrice[i][j] = FLOOR;
        }
    }

    /* Deuxième lecture : remplir la matrice */
    for (i = 0; i < rows; i++)
    {
        if (fgets(line, sizeof(line), file) == NULL)
        {
            grid_free(grid);
            fclose(file);
            return NULL;
        }

        length = (int)strcspn(line, "\r\n");

        for (j = 0; j < length; j++)
        {
            switch (line[j])
            {
                case '#':
                    grid->matrice[i][j] = WALL;
                    break;

                case '@':
                    grid->matrice[i][j] = PLAYER;
                    break;

                case '$':
                    grid->matrice[i][j] = BOX;
                    break;

                case '.':
                    grid->matrice[i][j] = TARGET;
                    grid->nb_targets++;
                    break;

                case '*':
                    grid->matrice[i][j] = BOX_TARGET;
                    grid->nb_targets++;
                    grid->box_targets++;
                    break;

                case '+':
                    grid->matrice[i][j] = PLAYER_TARGET;
                    grid->nb_targets++;
                    break;

                case ' ':
                    grid->matrice[i][j] = FLOOR;
                    break;

                default:
                    grid_free(grid);
                    fclose(file);
                    return NULL;
            }
        }
    }

    fclose(file);
    return grid;
}

/* Lire une ligne du fichier des scores : 1 si elle est valide */
static int parse_line(const char *line, Score *s, char *replay)
{
    return sscanf(line, "%d %d %d %lf %d %4095s",
                  &s->level_id, &s->best_steps, &s->best_pushes,
                  &s->best_time, &s->value, replay) == 6;
}

/* Écrire un score sur une ligne */
static void write_line(FILE *file, const Score *s)
{
    const char *replay = "-";

    if (s->replay_moves != NULL && s->replay_moves[0] != '\0')
        replay = s->replay_moves;

    fprintf(file, "%d %d %d %.2f %d %s\n",
            s->level_id, s->best_steps, s->best_pushes,
            s->best_time, s->value, replay);
}

/* Charger le meilleur score d'un niveau */
int storage_load_score(int level_id, Score *score)
{
    FILE *file;
    char line[LINE_SIZE];
    char replay[4096];
    Score read;

    if (score == NULL || level_id <= 0)
        return 0;

    memset(score, 0, sizeof(*score));
    score->level_id = level_id;

    file = fopen(SCORES_FILE, "r");

    if (file == NULL)
        return 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (!parse_line(line, &read, replay) || read.level_id != level_id)
            continue;

        read.replay_moves = NULL;

        if (strcmp(replay, "-") != 0)
        {
            read.replay_moves = malloc(strlen(replay) + 1);

            if (read.replay_moves == NULL)
            {
                fclose(file);
                return 0;
            }

            strcpy(read.replay_moves, replay);
        }

        *score = read;
        fclose(file);
        return 1;
    }

    fclose(file);
    return 0;
}

/* Enregistrer ou actualiser le meilleur score */
int storage_save_score(const Score *score)
{
    FILE *old_file;
    FILE *new_file;
    char line[LINE_SIZE];
    char replay[4096];
    Score old;
    int found = 0;

    if (score == NULL || score->level_id <= 0)
        return 0;

    new_file = fopen(TEMP_FILE, "w");

    if (new_file == NULL)
        return 0;

    old_file = fopen(SCORES_FILE, "r");

    if (old_file != NULL)
    {
        while (fgets(line, sizeof(line), old_file) != NULL)
        {
            if (!parse_line(line, &old, replay) ||
                old.level_id != score->level_id)
            {
                fputs(line, new_file);      /* autre ligne : on la garde */
            }
            else if (!found)
            {
                found = 1;

                if (score->value > old.value)
                    write_line(new_file, score);
                else
                    fputs(line, new_file);
            }
            /* sinon : doublon du même niveau, on l'ignore */
        }

        fclose(old_file);
    }

    if (!found)
        write_line(new_file, score);

    if (fclose(new_file) != 0)
    {
        remove(TEMP_FILE);
        return 0;
    }

    remove(SCORES_FILE);

    return rename(TEMP_FILE, SCORES_FILE) == 0;
}

/* Libérer la mémoire du replay */
void storage_free_score(Score *score)
{
    if (score != NULL)
    {
        free(score->replay_moves);
        score->replay_moves = NULL;
    }
}
