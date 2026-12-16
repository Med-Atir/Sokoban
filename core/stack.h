//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//

#ifndef BFS_H
#define BFS_H
#include "core/grid.h"

typedef struct pilecellule {
    Grid* grid;
    char* chemin;
    int profond;
    struct pilecellule* suivant;
}PileCellule;

typedef PileCellule* Pile;

static Pile pile_init();
static int pile_vide(Pile p);
static int empiler();
static void depiler();
static void pile_destroy();


#endif