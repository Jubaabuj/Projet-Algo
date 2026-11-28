#ifndef TABLEAU_H
#define TABLEAU_H

#include "etudiant.h"

typedef struct TabEtu {
    etudiant *E;
    int taille;
    int capacite;

}TabEtu;
void vider(); // c'est juste pour vider le buffer si l'utilisateur a commis une erreur et pas affecter les prochaine fonction
int InitTab(TabEtu *T, int capacite);
void AjoutTab(TabEtu *T);
etudiant RechTab(TabEtu *T, float moy);
void SuppTab(TabEtu *T, char s[]);
void AfchTabUp(TabEtu *T);
void TopkTab(TabEtu *T);
void AleaTaB();

#endif