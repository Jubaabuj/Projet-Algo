#ifndef ARBRE_H
#define ARBRE_H

#include "etudiant.h"
#include <stdio.h>
#include <stdlib.h>

 // (ABR) indexé sur la moyenne générale.
// Clé = somme des 5 notes (entier) = 5 x moyenne. Comparaison exacte,
 //Moyennes identiques : les doublons vont dans le sous-arbre DROIT.
    //Invariant : gauche < cle <= droit.
 
 
 
   
     
 

typedef struct NoeudABR {
    etudiant e;
    struct NoeudABR *gauche;
    struct NoeudABR *droit;
} NoeudABR;

// Insère un étudiant. 
NoeudABR *inserer_abr(NoeudABR *a, etudiant e);


int  rechercher_abr(NoeudABR *a, float moyenne);// booleen 1 si au moins un etd a cette moyenne ,0sinon

// Nombre d'étudiants ayant exactement cette moyenne.
int  compter_abr(NoeudABR *a, float moyenne);

// Affiche les k meilleurs étudiants (parcours décroissant qui s'arrête après k)
void topk_abr(NoeudABR *a, int k);

NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime);

// moyenne croissante (parcours infixe)
void afficher_croissant_abr(NoeudABR *a);

 //reemplir et return le nimbre  d element copies 
int  parcours_croissant_abr(NoeudABR *a, etudiant *tab);


// Hauteur (nombre de niveaux) et nombre  d etudiants .
int  hauteur_abr(NoeudABR *a);
int  taille_abr(NoeudABR *a);

//liberer arbre 
void detruit_arbre(NoeudABR *a);

NoeudABR *construire_abr_equilibre(etudiant *tab, int n);

#endif
