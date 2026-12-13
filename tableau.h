/* tableau.h — dynamic array kept sorted by ascending average. */

#ifndef TABLEAU_H
#define TABLEAU_H

#include "etudiant.h"

/* E holds taille students, capacite is the allocated size */
typedef struct TabEtu {
    etudiant *E;
    int taille;
    int capacite;

}TabEtu;

void vider();                                    /* flush rest of stdin line */
int InitTab(TabEtu *T, int capacite);            /* 1 on success */
int InserTab(TabEtu *T, etudiant e);             /* sorted insert, O(n) */
void AjoutTab(TabEtu *T);                        /* interactive insert */
int Dichotomie(TabEtu *T, float moy, int* Debut, int* Fin); /* binary search, -1 if absent; Debut/Fin = duplicate range */
void RechTab(TabEtu *T);                         /* interactive search */
void SuppTab(TabEtu *T);                         /* interactive delete */
void AfchTabUp(TabEtu *T);                       /* ascending print */
void TopkTab(TabEtu *T);                         /* k best students */
void AleaTaB(TabEtu *T);                         /* n random students */
void LibTab(TabEtu *T);                          /* free + reset */

#endif
