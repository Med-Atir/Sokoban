// Tests du moteur (core/ + storage/) -- branche "testing".
// Ne modifie aucun fichier du projet ; ecrit seulement data/scores.txt
// dans le dossier courant, donc lancer depuis un dossier de travail :
//
//   gcc -std=c17 -Wall -Wextra -I. tests/test_engine.c core/*.c storage/*.c -o test_engine
//   mkdir -p /tmp/sokotest/data && ln -sfn "$PWD/assets" /tmp/sokotest/assets
//   (cd /tmp/sokotest && "$OLDPWD/test_engine")
#include "core/game.h"
#include "core/bfs.h"
#include "core/rules.h"
#include "storage/storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int failures = 0;
#define CHECK(cond, name) do { \
    printf("[%s] %s\n", (cond) ? "PASS" : "FAIL", name); \
    if (!(cond)) failures++; } while (0)

static int grids_equal(const Grid *a, const Grid *b) {
    if (a->rows != b->rows || a->cols != b->cols || a->box_targets != b->box_targets) return 0;
    for (int i = 0; i < a->rows; i++)
        for (int j = 0; j < a->cols; j++)
            if (a->matrice[i][j] != b->matrice[i][j]) return 0;
    return 1;
}

static void play(Game_State *g, const char *moves) {
    for (size_t i = 0; moves[i]; i++) game_move(g, switch_dir(moves[i]));
}

/* Solveur : chaque niveau a une solution, et la rejouer gagne. */
static void test_solver_all_levels(void) {
    int n = storage_count_levels();
    CHECK(n > 0, "storage_count_levels trouve des niveaux");
    for (int l = 1; l <= n; l++) {
        Game_State *g = game_init(l);
        char name[128];
        snprintf(name, sizeof name, "niveau %d : game_init", l);
        CHECK(g != NULL, name);
        if (!g) continue;
        clock_t t0 = clock();
        char *sol = optimal(g->grid);
        double dt = (double)(clock() - t0) / CLOCKS_PER_SEC;
        snprintf(name, sizeof name, "niveau %d : solution BFS (%zu coups, %.2fs)",
                 l, sol ? strlen(sol) : 0, dt);
        CHECK(sol != NULL, name);
        if (sol) {
            play(g, sol);
            snprintf(name, sizeof name, "niveau %d : rejouer la solution gagne", l);
            CHECK(g->status == WON, name);
            free(sol);
        }
        game_destroy(g);
    }
}

/* Undo : annuler tous les coups restaure la grille de depart. */
static void test_undo_restores_grid(void) {
    Game_State *g = game_init(5);
    if (!g) { CHECK(0, "undo : game_init(5)"); return; }
    Grid *start = grid_clone(g->grid);
    srand(42);
    for (int k = 0; k < 200 && g->status == PLAYING; k++) game_move(g, (Directions)(rand() % 4));
    g->undo_remaining = 100000;
    while (game_undo(g)) {}
    CHECK(grids_equal(start, g->grid), "undo : annuler tous les coups restaure la grille");
    grid_free(start);
    game_destroy(g);
}

/* Menu Victoire, bouton "Solution Optimale" : meme ordre que ui_menus.c corrige
 * (chemin demande tant que status == WON, puis game_reset), et le chemin rejoue gagne. */
static void test_win_screen_optimal_solution(void) {
    Game_State *g = game_init(3);
    char *sol = optimal(g->grid);
    play(g, sol);
    free(sol);
    char *op = game_get_optimal_chemin(g);
    game_reset(g);
    int step = 0;
    while (op && game_step_play(g, op, step)) step++;
    CHECK(op != NULL && g->status == WON, "menu Victoire : 'Solution Optimale' renvoie un chemin qui gagne");
    free(op);
    game_destroy(g);
}

/* BUG ui_menus.c:375 -- le bouton "Replay" en jeu appelle game_replay(),
 * qui exige status == WON (game.c:210). */
static void test_replay_button_while_playing(void) {
    Game_State *g = game_init(3);
    game_move(g, UP);
    char *r = game_replay(g);
    CHECK(r != NULL, "BUG barre de jeu : 'Replay' pendant la partie renvoie des coups");
    free(r);
    game_destroy(g);
}

/* BUG ui_menus.c:418 -- "Niveau Suivant" passe en MENU_PLAY sans verifier
 * que game_init() a reussi. On montre ici que game_init peut renvoyer NULL. */
static void test_game_init_can_fail(void) {
    Game_State *g = game_init(storage_count_levels() + 1);
    CHECK(g == NULL, "game_init sur un niveau absent renvoie NULL (ui_menus.c:418 doit le verifier)");
    game_destroy(g);
}

/* Conception game.c:146 -- redo rend un undo : undo+redo ne coute rien. */
static void test_undo_quota_refunded_by_redo(void) {
    Game_State *g = game_init(3);
    game_move(g, UP);
    int before = g->undo_remaining;
    game_undo(g);
    game_redo(g);
    CHECK(g->undo_remaining < before, "quota : undo puis redo consomme un undo");
    game_destroy(g);
}

/* BUG storage.c:179 -- replay lu avec %4095s et lignes de 5000 octets,
 * mais ecrit en entier : un long replay ne se relit pas a l'identique. */
static void test_long_replay_roundtrip(void) {
    enum { LEN = 6000 };
    char *moves = malloc(LEN + 1);
    for (int i = 0; i < LEN; i++) moves[i] = "UDLR"[i % 4];
    moves[LEN] = '\0';
    Score s = { .level_id = 1, .best_steps = LEN, .best_pushes = 0,
                .best_time = 1.0, .replay_moves = moves, .value = 999999 };
    int saved = storage_save_score(&s);
    CHECK(saved, "storage : sauvegarde d'un score (dossier data/ present)");
    Score back = {0};
    int loaded = storage_load_score(1, &back);
    CHECK(loaded && back.replay_moves && strcmp(back.replay_moves, moves) == 0,
          "BUG storage : un replay de 6000 coups se relit a l'identique");
    storage_free_score(&back);
    free(moves);
    remove("data/scores.txt");
}

/* Limite rules.c:222 -- seuls les coins sont detectes comme blocages.
 * Une caisse collee au mur du haut sans cible sur ce mur est perdue. */
static void test_deadlock_along_wall(void) {
    Grid *g = grid_init(5, 7);
    for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++)
        g->matrice[i][j] = (i == 0 || i == 4 || j == 0 || j == 6) ? WALL : FLOOR;
    g->matrice[1][3] = BOX;      /* contre le mur du haut, pas dans un coin */
    g->matrice[3][3] = TARGET;
    g->matrice[2][1] = PLAYER;
    g->nb_targets = 1;
    CHECK(rules_lost(g), "LIMITE rules_lost : caisse bloquee le long d'un mur detectee");
    grid_free(g);
}

int main(void) {
    test_solver_all_levels();
    test_undo_restores_grid();
    test_win_screen_optimal_solution();
    test_replay_button_while_playing();
    test_game_init_can_fail();
    test_undo_quota_refunded_by_redo();
    test_long_replay_roundtrip();
    test_deadlock_along_wall();
    printf("\n%d echec(s)\n", failures);
    return failures != 0;
}
