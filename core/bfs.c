//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//
#include "core/grid.h"
#include "core/bfs.h"
#include "core/game.h"
#include <string.h>
#include <stdlib.h>


char* optimal(const Grid* grid) { // U : UP / D : DOWN / L : LEFT / R : RIGHT / NULL : NONE

}
Directions bfs_hint(const Grid* grid) {
    char* path = optimal(grid);
    Directions hint = DIR_NONE;
    if (path != NULL) {
        if (path[0] != '\0')
            hint = str_to_dir(path[0]);
        free(path);
    }
    return hint;
}
BfsFile bfs_init(void) {
    BfsFile f = (BfsFile)malloc(sizeof(fifo));
    if (f != NULL) {
        f->head = NULL;
        f->tail = NULL;
        f->taille = 0;
    }
    return f;
}
int bfs_vide(BfsFile f) {
    return (f == NULL || f->taille == 0);
}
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
void bfs_destroy(BfsFile f) {
    if (f == NULL)
      return;
    while (!bfs_vide(f))
        defiler(f);
    free(f);
}