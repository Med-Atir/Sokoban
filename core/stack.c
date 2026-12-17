//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//
#include "core/stack.h"
#include <stddef.h>
#include <stdlib.h>

Pile pile_init(void) {
    Pile p = (Pile)malloc(sizeof(filo));
    if (p != NULL) {
        p->pile = NULL;
        p->taille = 0;
    }
    return p;
}
int pile_vide(Pile p) {
    return p == NULL || p->taille == 0;
}
int empiler(Pile p,Directions dir,Position pos,int pu_box) {
    if (p != NULL) {
        MvtCellule* c = (MvtCellule*)malloc(sizeof(MvtCellule));
        if (c != NULL) {
            c->dir = dir;
            c->pos = pos;
            c->pushed_box = pu_box;
            c->suivant = NULL;
            if (!pile_vide(p)) {
                c->suivant = p->pile;
            }
            p->pile = c;
            p->taille++;
            return 1;
        }
    }
    return 0;
}
void depiler(Pile p) {
    if (!pile_vide(p)) {
        MvtCellule* q = p->pile;
        p->pile = p->pile->suivant;
        p->taille--;
        free(q);
    }
}
void pile_destroy(Pile p) {
    pile_clear(p);
    free(p);
}
void pile_clear(Pile p) {
    if (!pile_vide(p)) {
        for (int i = 0;i<p->taille;i++) {
            MvtCellule* q = p->pile;
            p->pile = p->pile->suivant;
            free(q);
        }
        p->taille = 0;
    }
}
static char switch_str(Directions dir) {
    char c;
    switch (dir) {
        case UP:
            c = 'U';
            break;
        case DOWN:
            c = 'D';
            break;
        case LEFT:
            c = 'L';
            break;
        case RIGHT:
            c = 'R';
            break;
        default:
            c = 'N';
            break;
    }
    return c;
}
char* to_string(Pile p) {
    if (pile_vide(p)) {
        return NULL;
    }
    MvtCellule* q = p->pile;
    int taille = p->taille;
    char* revert = (char*)malloc(taille*sizeof(char)+1);
    if (revert != NULL) {
        for (int i = 0;i<taille;i++) {
            revert[taille-1-i] = switch_str(q->dir);
            q = q->suivant;
        }
        revert[taille] = '\0';
    }
    return revert;
}