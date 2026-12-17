
#include "storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Libérer une grille créée dans storage_load_level */
static void storage_free_grid(Grid *grid)
{
    int i;

    if (grid == NULL)
        return;

    if (grid->matrice != NULL)
    {
        for (i = 0; i < grid->rows; i++)
            free(grid->matrice[i]);

        free(grid->matrice);
    }

    free(grid);
}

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
        length = (int)strlen(line);

        while (length > 0 &&
               (line[length - 1] == '\n' ||
                line[length - 1] == '\r'))
        {
            length--;
        }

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

    /* Créer la grille */
    grid = malloc(sizeof(Grid));

    if (grid == NULL)
    {
        fclose(file);
        return NULL;
    }

    grid->rows = rows;
    grid->cols = cols;
    grid->nb_targets = 0;
    grid->box_targets = 0;

    grid->matrice = malloc(rows * sizeof(Cases *));

    if (grid->matrice == NULL)
    {
        free(grid);
        fclose(file);
        return NULL;
    }

    for (i = 0; i < rows; i++)
    {
        grid->matrice[i] = malloc(cols * sizeof(Cases));

        if (grid->matrice[i] == NULL)
        {
            grid->rows = i;
            storage_free_grid(grid);
            fclose(file);
            return NULL;
        }

        for (j = 0; j < cols; j++)
            grid->matrice[i][j] = FLOOR;
    }

    /* Deuxième lecture : remplir la matrice */
    for (i = 0; i < rows; i++)
    {
        if (fgets(line, sizeof(line), file) == NULL)
        {
            storage_free_grid(grid);
            fclose(file);
            return NULL;
        }

        length = (int)strlen(line);

        while (length > 0 &&
               (line[length - 1] == '\n' ||
                line[length - 1] == '\r'))
        {
            length--;
        }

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
                    storage_free_grid(grid);
                    fclose(file);
                    return NULL;
            }
        }
    }

    fclose(file);
    return grid;
}

/* Charger le meilleur score d'un niveau */
int storage_load_score(int level_id, Score *score)
{
    FILE *file;
    int id, steps, pushes;
    double time;
    char replay[1024];

    if (score == NULL)
        return 0;

    score->level_id = level_id;
    score->best_steps = 0;
    score->best_pushes = 0;
    score->best_time = 0.0;
    score->replay_moves = NULL;

    file = fopen("data/scores.txt", "r");

    if (file == NULL)
        return 0;

    while (fscanf(file, "%d %d %d %lf %1023s",
                  &id, &steps, &pushes, &time, replay) == 5)
    {
        if (id == level_id)
        {
            score->level_id = id;
            score->best_steps = steps;
            score->best_pushes = pushes;
            score->best_time = time;

            if (strcmp(replay, "-") != 0)
            {
                score->replay_moves = malloc(strlen(replay) + 1);

                if (score->replay_moves == NULL)
                {
                    fclose(file);
                    return 0;
                }

                strcpy(score->replay_moves, replay);
            }

            fclose(file);
            return 1;
        }
    }

    fclose(file);
    return 0;
}

/* Comparer deux scores : déplacements, poussées, puis temps */
static int is_better_score(const Score *new_score,
                           const Score *old_score)
{
    if (new_score->best_steps < old_score->best_steps)
        return 1;

    if (new_score->best_steps > old_score->best_steps)
        return 0;

    if (new_score->best_pushes < old_score->best_pushes)
        return 1;

    if (new_score->best_pushes > old_score->best_pushes)
        return 0;

    return new_score->best_time < old_score->best_time;
}

/* Enregistrer ou actualiser le meilleur score */
int storage_save_score(const Score *score)
{
    FILE *old_file;
    FILE *new_file;
    char line[2048];
    char replay[1024];
    Score old_score;
    int id, steps, pushes;
    int found = 0;
    int write_new_score = 1;
    int file_exists = 0;

    if (score == NULL || score->level_id <= 0)
        return 0;

    old_file = fopen("data/scores.txt", "r");

    if (old_file != NULL)
        file_exists = 1;

    new_file = fopen("data/scores.tmp", "w");

    if (new_file == NULL)
    {
        if (old_file != NULL)
            fclose(old_file);

        return 0;
    }

    if (old_file != NULL)
    {
        while (fgets(line, sizeof(line), old_file) != NULL)
        {
            if (sscanf(line, "%d %d %d %lf %1023s",
                       &id, &steps, &pushes,
                       &old_score.best_time, replay) == 5)
            {
                if (id == score->level_id)
                {
                    if (!found)
                    {
                        found = 1;

                        old_score.level_id = id;
                        old_score.best_steps = steps;
                        old_score.best_pushes = pushes;

                        write_new_score =
                            is_better_score(score, &old_score);

                        if (write_new_score)
                        {
                            fprintf(new_file, "%d %d %d %.2f %s\n",
                                    score->level_id,
                                    score->best_steps,
                                    score->best_pushes,
                                    score->best_time,
                                    score->replay_moves != NULL
                                        ? score->replay_moves : "-");
                        }
                        else
                        {
                            fputs(line, new_file);
                        }
                    }

                    /* Ignorer les éventuels doublons du niveau */
                }
                else
                {
                    fputs(line, new_file);
                }
            }
            else
            {
                fputs(line, new_file);
            }
        }

        fclose(old_file);
    }

    /* Ajouter le score si le niveau n'existait pas */
    if (!found)
    {
        fprintf(new_file, "%d %d %d %.2f %s\n",
                score->level_id,
                score->best_steps,
                score->best_pushes,
                score->best_time,
                score->replay_moves != NULL
                    ? score->replay_moves : "-");
    }

    if (fclose(new_file) != 0)
    {
        remove("data/scores.tmp");
        return 0;
    }

    /* Remplacer l'ancien fichier par le nouveau */
    if (file_exists)
        remove("data/scores.txt");

    if (rename("data/scores.tmp", "data/scores.txt") != 0)
    {
        remove("data/scores.tmp");
        return 0;
    }

    return 1;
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
