//
// THIS FILE HAS BEEN CREATED AND WRITEN 95% BY HANDS BY : ATIR MOHAMMED
//
#include "core/grid.h"
#include "core/bfs.h"
#include "core/game.h"
#include <string.h>
#include <stdlib.h>

#define BFS_MAX_STATES 300000

// computes a 64 bits fingerprint of the whole grid (FNV-1a hash)
// two grids with the same cells give the same hash, this is how the bfs
// knows a position was already seen without comparing the grids cell by cell
static unsigned long long hash_bfs(const Grid* grid) {
    if (grid == NULL || grid->matrice == NULL)
        return 0;
    unsigned long long hash = 14695981039346656037ULL;//FnV offset basis (ULL : unsigned long long) so we dont have any probleme if 0;
    for (int i=0;i<grid->rows;i++) {
        for (int j=0;j<grid->cols;j++) {
            hash ^=(unsigned long long)grid->matrice[i][j];
            hash *= 1099511628211ULL; // FnV std prime
        }
    }
    return hash;
}
// creates the hash table of visited positions with max buckets
// (we use 100003, a prime number, so the hashes are spread well)
// each bucket is a linked list of hashes (collisions go in the same list)
// returns NULL if max <= 0 or malloc/calloc fails
Visited* visited_init(int max) {
    if (max <= 0)
        return NULL;
    Visited* v = (Visited*)malloc(sizeof(Visited));
    if (v != NULL) {
        v->max = max;
        v->nb = 0;
        v->tab = (VisitedCel**)calloc(max,sizeof(VisitedCel*));
        if (v->tab == NULL) {
            free(v);
            return NULL;
        }
    }
    return v;
}
// 1 if this hash is already in the table (position already explored), 0 otherwise
// we only walk the list of ONE bucket : hash % max
int visited_countains(const Visited* v,unsigned long long hash) {
    if (v != NULL && v->tab != NULL && v->max > 0) {
        int index = (int)(hash % (unsigned long long)v->max);
        VisitedCel* p = v->tab[index];
        while (p != NULL) {
            if (p->hash == hash)
                return 1;
            p = p->suivant;
        }
    }
    return 0;
}
// adds a hash at the head of its bucket list and increments v->nb
// v->nb is also used by optimal() as the counter for the BFS_MAX_STATES limit
// returns 1 if inserted, 0 on error
int visited_insert(Visited* v,unsigned long long hash) {
    if (v == NULL || v->tab == NULL || v->max <= 0) {
        return 0;
    }
    VisitedCel* p = (VisitedCel*)malloc(sizeof(VisitedCel));
    if (p == NULL)
        return 0;
    int i = (int)(hash % (unsigned long long)v->max);
    p->suivant = v->tab[i];
    p->hash = hash;
    v->tab[i] = p;
    v->nb++;
    return 1;
}
// frees every cell of every bucket, then the table, then the struct itself
void visited_destroy(Visited* v) {
    if (v != NULL && v->tab != NULL) {
        VisitedCel* p;
        for (int i = 0;i<v->max;i++) {
            while (v->tab[i] != NULL) {
                p = v->tab[i];
                v->tab[i] = v->tab[i]->suivant;
                free(p);
            }
        }
        free(v->tab);
    }
    free(v);
}

// THE SOLVER : breadth first search (BFS) from the given grid
// the queue holds (grid copy + path to reach it), we explore all positions at
// 1 move, then 2 moves ... so the FIRST winning position found is the SHORTEST solution
// - positions already seen (hash table) are skipped
// - positions where a box is stuck (rules_lost) are skipped, they can never win
// - after BFS_MAX_STATES positions we give up and return NULL so the game never freezes
// returns the solution like "LUDRRU", "" if the grid is already won,
// NULL if no solution / too hard / malloc failed. the caller frees the string
char* optimal(const Grid* grid) {// this method has been fixed by ai: gemini ( a problem in the bfs logic)
    if (grid == NULL)
        return NULL;
    if (rules_won(grid)) {
        char* vide = (char*)malloc(1);
        if (vide != NULL)
            vide[0] = '\0';
        return vide;
    }
    BfsFile f = bfs_init();
    if (f == NULL)
        return NULL;
    Visited *v = visited_init(100003);
    if (v == NULL) {
        bfs_destroy(f);
        return NULL;
    }
    Grid* cop = grid_clone(grid);
    if (cop == NULL) {
        visited_destroy(v);
        bfs_destroy(f);
        return NULL;
    }
    unsigned long long hash = hash_bfs(cop);
    if (!visited_insert(v,hash)) {
        grid_free(cop);
        visited_destroy(v);
        bfs_destroy(f);
        return NULL;
    }
    if (!enfiler(f,cop,"",0)) {
        grid_free(cop);
        visited_destroy(v);
        bfs_destroy(f);
        return NULL;
    }
    const Directions dir[4] = {UP,DOWN,LEFT,RIGHT};
    while (!bfs_vide(f)) {
        if (v->nb > BFS_MAX_STATES) {
            visited_destroy(v);
            bfs_destroy(f);
            return NULL;
        }
        BfsCellule* current = f->head;
        size_t len = strlen(current->chemin);
        Position pos = grid_find_player(current->grid);
        if (pos.col == -1) {
            defiler(f);
            continue;
        }
        for (int d = 0;d<4;d++) {
            if (!rules_can_move(current->grid,pos,dir[d]))
                continue;
            Grid* next = grid_clone(current->grid);
            if (next == NULL) {
                visited_destroy(v);
                bfs_destroy(f);
                return NULL;
            }
            Position next_pos = pos;
            int pushed_box = 0;
            rules_move(next,&next_pos,dir[d],&pushed_box);
            if (rules_won(next)) {
                char* solution = (char*)malloc(len + 2);
                if (solution != NULL) {
                    memcpy(solution,current->chemin,len);
                    solution[len] = switch_str(dir[d]);
                    solution[len + 1] = '\0';
                }
                grid_free(next);
                visited_destroy(v);
                bfs_destroy(f);
                return solution;
            }
            if (rules_lost(next)) {
                grid_free(next);
                continue;
            }
            unsigned long long h = hash_bfs(next);
            if (visited_countains(v,h)) {
                grid_free(next);
                continue;
            }
            if (!visited_insert(v,h)) {
                grid_free(next);
                visited_destroy(v);
                bfs_destroy(f);
                return NULL;
            }
            char* next_path = (char*)malloc(len + 2);
            if (next_path == NULL) {
                grid_free(next);
                visited_destroy(v);
                bfs_destroy(f);
                return NULL;
            }
            memcpy(next_path,current->chemin,len);
            next_path[len] = switch_str(dir[d]);
            next_path[len + 1] = '\0';
            if (!enfiler(f,next,next_path,current->profond + 1)) {
                free(next_path);
                grid_free(next);
                visited_destroy(v);
                bfs_destroy(f);
                return NULL;
            }
            free(next_path);
        }
        defiler(f);
    }
    visited_destroy(v);
    bfs_destroy(f);
    return NULL;
}

// the hint is just the FIRST move of the optimal solution
// returns DIR_NONE if there is no solution (or the solver gave up)
Directions bfs_hint(const Grid* grid) {
    char* path = optimal(grid);
    Directions hint = DIR_NONE;
    if (path != NULL) {
        if (path[0] != '\0')
            hint = switch_dir(path[0]);
        free(path);
    }
    return hint;
}
// creates an empty FIFO queue for the bfs (head = tail = NULL)
// returns NULL if malloc fails
BfsFile bfs_init(void) {
    BfsFile f = (BfsFile)malloc(sizeof(fifo));
    if (f != NULL) {
        f->head = NULL;
        f->tail = NULL;
        f->taille = 0;
    }
    return f;
}
// 1 if the queue is empty (or NULL), 0 otherwise
int bfs_vide(BfsFile f) {
    return (f == NULL || f->taille == 0);
}
// adds a position at the END of the queue (FIFO)
// the queue takes ownership of grid (it will be freed by defiler)
// chemin is COPIED, so the caller can free its own string after
// profond = depth = number of moves from the start
// returns 1 if added, 0 on error (then grid is NOT freed, the caller does it)
int enfiler(BfsFile f,Grid* grid,const char* chemin,int profond) {
    if (f == NULL || grid == NULL || chemin == NULL)
        return 0;
    BfsCellule* p = (BfsCellule*)malloc(sizeof(BfsCellule));
    if (p == NULL)
        return 0;
    p->chemin = (char*)malloc(strlen(chemin)+1);
    if (p->chemin == NULL) {
        free(p);
        return 0;
    }
    int chemin_taille = (int)strlen(chemin);
    for (int i=0;i<chemin_taille;i++)
        p->chemin[i] = chemin[i];
    p->chemin[chemin_taille] = '\0';
    p->grid = grid;
    p->profond = profond;
    p->suivant = NULL;
    if (f->taille == 0) {
        f->head = p;
        f->tail = p;
    }
    else {
        f->tail->suivant = p;
        f->tail = p;
    }
    f->taille++;
    return 1;
}
// removes the FIRST position of the queue and frees its path and its grid
void defiler(BfsFile f) {
    if (bfs_vide(f))
        return;
    BfsCellule* p = f->head;
    f->head = f->head->suivant;
    free(p->chemin);
    grid_free(p->grid);
    free(p);
    f->taille--;
    if (f->head == NULL)
        f->tail = NULL;
}
// empties the queue (frees every grid and path) then frees the queue itself
void bfs_destroy(BfsFile f) {
    if (f == NULL)
      return;
    while (!bfs_vide(f))
        defiler(f);
    free(f);
}