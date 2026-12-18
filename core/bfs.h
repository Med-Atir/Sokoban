//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//

#ifndef BFS_H
#define BFS_H
#include "core/grid.h"

typedef struct bfscellule {
    Grid* grid;
    char* chemin;
    int profond;
    struct bfscellule* suivant;
}BfsCellule;

typedef struct {
    int taille;
    BfsCellule* head;
    BfsCellule* tail;
}fifo;

typedef fifo* BfsFile;

typedef struct visitedcel{
    unsigned long long hash;
    struct visitedcel* suivant;
}VisitedCel;

typedef struct visited {
    VisitedCel** tab;
    int nb;
    int max;
}Visited;
char* optimal(const Grid* grid);// U : UP / D : DOWN / L : LEFT / R : RIGHT / NULL : NONE
Directions bfs_hint(const Grid* grid);
BfsFile bfs_init(void);
int bfs_vide(BfsFile f);
int enfiler(BfsFile f,Grid* grid,const char* chemin,int profond);
void defiler(BfsFile f);
void bfs_destroy(BfsFile f);


#endif