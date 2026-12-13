#ifndef ARBRE_H
#define ARBRE_H

#include "etudiant.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct NoeudABR {
<<<<<<< HEAD
    etudiant e;               /* stocke par valeur */
=======
    etudiant e;             /* stored by value */
>>>>>>> e6a8b87b7e47bca7faaf5d4fa8da8e0f5e3ddba9
    struct NoeudABR *gauche;
    struct NoeudABR *droit;
} NoeudABR;

NoeudABR *inserer_abr(NoeudABR *a, etudiant e);             /* O(h) */
int  rechercher_abr(NoeudABR *a, float moyenne);            /* 1 if found, O(h) */
int  compter_abr(NoeudABR *a, float moyenne);               /* O(h + matches) */
void topk_abr(NoeudABR *a);                          /* k best averages */
NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime); /* first match, O(h) */
void afficher_croissant_abr(NoeudABR *a);                   /* in-order print */
int  parcours_croissant_abr(NoeudABR *a, etudiant *tab);    /* in-order copy; tab big enough */
int  hauteur_abr(NoeudABR *a);                              /* O(n) */
int  taille_abr(NoeudABR *a);                               /* O(n) */
void detruit_arbre(NoeudABR *a);
NoeudABR *construire_abr_equilibre(etudiant *tab, int n);   /* from sorted array */
NoeudABR *generer_abr_etudiant(NoeudABR *a);

#endif