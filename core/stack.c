//
// THIS FILE HAS BEEN CREATED AND WRITEN 100% BY HANDS BY : ATIR MOHAMMED
//
#include "core/stack.h"
#include <stddef.h>
#include <stdlib.h>

#include "game.h"

// creates an EMPTY undo/redo stack (no cell yet, taille = 0)
// returns NULL if malloc fails, so always check it before using it
Pile pile_init(void) {
    Pile p = (Pile)malloc(sizeof(filo));
    if (p != NULL) {
        p->pile = NULL;
        p->taille = 0;
    }
    return p;
}
// 1 if the stack is empty (or NULL), 0 otherwise
// a NULL stack counts as empty so the other functions never touch a NULL pointer
int pile_vide(Pile p) {
    return p == NULL || p->taille == 0;
}
// pushes one move on TOP of the stack (LIFO) :
// dir = the direction played, pos = the OLD player position (before the move)
// pu_box = 1 if this move pushed a box (needed by undo to bring the box back)
// returns 1 if pushed, 0 if p is NULL or malloc failed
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
// removes the top move and frees its cell (does nothing if the stack is empty)
// read p->pile BEFORE calling it if you need the move, after this it is gone
void depiler(Pile p) {
    if (!pile_vide(p)) {
        MvtCellule* q = p->pile;
        p->pile = p->pile->suivant;
        p->taille--;
        free(q);
    }
}
// frees every cell AND the stack itself, p cant be used after this
void pile_destroy(Pile p) {
    pile_clear(p);
    free(p);
}
// frees every cell but KEEPS the stack (taille back to 0), so it can be reused
// used by game_reset and by game_move to empty the redo stack after a new move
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
// turns the stack into a string of moves like "LUDRRU" (U/D/L/R)
// the top of the stack is the LAST move, so we write the string from the end
// to get the moves in the order they were played
// returns NULL if the stack is empty, the string must be freed by the caller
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