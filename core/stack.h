//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//

#ifndef PILE_H
#define PILE_H
#include "core/grid.h"

typedef struct mvtcellule {
    Directions dir;
    Position pos;
    int pushed_box; // int here is BOOL, DO NOT GET CONFUSED
    struct mvtcellule* suivant;
}MvtCellule;

typedef struct {
    MvtCellule* pile;
    int taille;
}filo;

typedef filo* MvtPile;

static mvt_Pile pile_init();
static int pile_vide(mvt_Pile p);
static int empiler();
static void depiler();
static void pile_destroy();


#endif