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

typedef filo* Pile;

Pile pile_init(void);
int pile_vide(Pile p);
int empiler(Pile p,Directions dir,Position pos,int pu_box);
void depiler(Pile p);
void pile_destroy(Pile p);
void pile_clear(Pile p);
char* to_string(Pile p);

#endif