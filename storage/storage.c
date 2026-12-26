
 /*
 * Fichier réalisé par Saoussan Lhawa
 * avec l'assistance de Claude pour la vérification et la correction du code.
 *
 * Prompt utilisé :
 * "Agis comme un assistant spécialisé en programmation C.
 * Analyse mon module Storage du projet Sokoban.
 * Vérifie la logique des fonctions, la gestion des fichiers,
 * les allocations mémoire et la compatibilité avec grid.h.
 * Identifie les erreurs et propose des corrections en conservant
 * autant que possible ma structure et mon code initial.
 * Explique chaque correction de manière simple et précise."
 */

#include "storage/storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define SCORES_FILE  "data/scores.txt"
#define TEMP_FILE    "data/scores.tmp"
#define BACKUP_FILE  "data/scores.bak"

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

/* Correction : Claude (Claude Code) - lit une ligne entiere quelle que soit sa longueur
 * (l'ancien tampon de 5000 octets coupait les longs replays). Chaine a liberer avec free().
 * Renvoie NULL a la fin du fichier ; *failed vaut 1 si la memoire a manque. */
static char *read_line(FILE *file, int *failed)
{
    size_t cap = 256;
    size_t len = 0;
    int c = EOF;
    char *buf = malloc(cap);

    *failed = 0;
    if (buf == NULL)
    {
        *failed = 1;
        return NULL;
    }

    while ((c = fgetc(file)) != EOF)
    {
        if (len + 1 >= cap)
        {
            char *bigger = realloc(buf, cap * 2);
            if (bigger == NULL)
            {
                free(buf);
                *failed = 1;
                return NULL;
            }
            buf = bigger;
            cap *= 2;
        }
        buf[len++] = (char)c;
        if (c == '\n')
            break;
    }

    if (len == 0)
    {
        free(buf);
        return NULL;
    }

    buf[len] = '\0';
    return buf;
}

/* Lire une ligne du fichier des scores : 1 si elle est valide.
 * Correction : Claude (Claude Code) - le replay n'est plus copie dans un tableau de 4096 :
 * on renvoie sa position et sa longueur dans la ligne. */
static int parse_line(const char *line, Score *s, const char **replay, size_t *replay_len)
{
    int offset = 0;

    if (sscanf(line, "%d %d %d %lf %d %n",
               &s->level_id, &s->best_steps, &s->best_pushes,
               &s->best_time, &s->value, &offset) != 5 || offset == 0)
        return 0;

    *replay = line + offset;
    *replay_len = strcspn(*replay, " \t\r\n");
    return *replay_len > 0;
}

/* Écrire un score sur une ligne */
static int write_line(FILE *file, const Score *s)
{
    const char *replay = "-";

    if (s->replay_moves != NULL && s->replay_moves[0] != '\0')
        replay = s->replay_moves;

    return fprintf(file, "%d %d %d %.2f %d %s\n",
                   s->level_id, s->best_steps, s->best_pushes,
                   s->best_time, s->value, replay) >= 0;
}

/* Charger le meilleur score d'un niveau */
int storage_load_score(int level_id, Score *score)
{
    FILE *file;
    char *line;
    const char *replay;
    size_t replay_len;
    int failed = 0;
    Score read;

    if (score == NULL || level_id <= 0)
        return 0;

    memset(score, 0, sizeof(*score));
    score->level_id = level_id;

    file = fopen(SCORES_FILE, "r");

    if (file == NULL)
        return 0;

    /* Correction : Claude (Claude Code) - lignes de longueur quelconque */
    while ((line = read_line(file, &failed)) != NULL)
    {
        if (!parse_line(line, &read, &replay, &replay_len) || read.level_id != level_id)
        {
            free(line);
            continue;
        }

        read.replay_moves = NULL;

        if (!(replay_len == 1 && replay[0] == '-'))
        {
            read.replay_moves = malloc(replay_len + 1);

            if (read.replay_moves == NULL)
            {
                free(line);
                fclose(file);
                return 0;
            }

            memcpy(read.replay_moves, replay, replay_len);
            read.replay_moves[replay_len] = '\0';
        }

        free(line);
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
    char *line;
    const char *replay;
    size_t replay_len;
    int failed = 0;
    Score old;
    int found = 0;
    int has_old_file = 0;

    if (score == NULL || score->level_id <= 0)
        return 0;

    new_file = fopen(TEMP_FILE, "w");

    if (new_file == NULL)
        return 0;

    old_file = fopen(SCORES_FILE, "r");

    if (old_file != NULL)
    {
        /* Correction : Claude (Claude Code) - lignes de longueur quelconque */
        while ((line = read_line(old_file, &failed)) != NULL)
        {
            if (!parse_line(line, &old, &replay, &replay_len) ||
                old.level_id != score->level_id)
            {
                if (fputs(line, new_file) == EOF)
                {
                    free(line);
                    fclose(old_file);
                    fclose(new_file);
                    remove(TEMP_FILE);
                    return 0;
                }
            }
            else if (!found)
            {
                found = 1;

                if (score->value > old.value)
                {
                    if (!write_line(new_file, score))
                    {
                        free(line);
                        fclose(old_file);
                        fclose(new_file);
                        remove(TEMP_FILE);
                        return 0;
                    }
                }
                else if (fputs(line, new_file) == EOF)
                {
                    free(line);
                    fclose(old_file);
                    fclose(new_file);
                    remove(TEMP_FILE);
                    return 0;
                }
            }
            /* Sinon : doublon du même niveau, on l'ignore */
            free(line);
        }

        fclose(old_file);
        has_old_file = 1;

        if (failed) /* Correction : Claude (Claude Code) - memoire insuffisante : on garde l'ancien fichier intact */
        {
            fclose(new_file);
            remove(TEMP_FILE);
            return 0;
        }
    }

    if (!found && !write_line(new_file, score))
    {
        fclose(new_file);
        remove(TEMP_FILE);
        return 0;
    }

    if (fclose(new_file) != 0)
    {
        remove(TEMP_FILE);
        return 0;
    }

    /* Sauvegarder l'ancien fichier avant son remplacement */
    if (has_old_file)
    {
        remove(BACKUP_FILE);

        if (rename(SCORES_FILE, BACKUP_FILE) != 0)
        {
            remove(TEMP_FILE);
            return 0;
        }
    }

    /* Remplacer l'ancien fichier par le nouveau */
    if (rename(TEMP_FILE, SCORES_FILE) != 0)
    {
        if (has_old_file)
            rename(BACKUP_FILE, SCORES_FILE);

        remove(TEMP_FILE);
        return 0;
    }

    if (has_old_file)
        remove(BACKUP_FILE);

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
