/*
 * arbre.h — Binary search tree (ABR) of students, keyed by general average.
 *
 * Invariant: left subtree < node average <= right subtree, so DUPLICATES are
 * always stored to the RIGHT. That property is what makes compter_abr and
 * topk_abr work correctly. Students are stored by value inside the nodes.
 * In complexity notes, `h` is the tree height: O(log n) when balanced,
 * O(n) in the worst case.
 */

#ifndef ARBRE_H
#define ARBRE_H

#include "etudiant.h"
#include <stdio.h>
#include <stdlib.h>

/*
 * One BST node.
 *   e              — student stored by value.
 *   gauche / droit — left (smaller averages) and right (larger or equal
 *                    averages) children.
 */
typedef struct NoeudABR {
    etudiant e;
    struct NoeudABR *gauche;
    struct NoeudABR *droit;
} NoeudABR;

/* Insert a student preserving the BST invariant. O(h). */
NoeudABR *inserer_abr(NoeudABR *a, etudiant e);

/* Return 1 if at least one student has this average, 0 otherwise. O(h). */
int  rechercher_abr(NoeudABR *a, float moyenne);

/* Count students with exactly this average. O(h + matches). */
int  compter_abr(NoeudABR *a, float moyenne);

/* Print the k highest-average students (reverse in-order, stops after k). */
void topk_abr(NoeudABR *a, int k);

/* Delete the first student with this average. supprime is set to 1 on
 * success. Returns the possibly new root. O(h). */
NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime);

/* Print all students in ascending average order (in-order traversal). */
void afficher_croissant_abr(NoeudABR *a);

/* Copy students into tab in ascending order; tab must be large enough.
 * Returns the number of students written. */
int  parcours_croissant_abr(NoeudABR *a, etudiant *tab);

/* Height in levels and total node count. Both O(n). */
int  hauteur_abr(NoeudABR *a);
int  taille_abr(NoeudABR *a);

/* Free every node of the tree. */
void detruit_arbre(NoeudABR *a);

/* Build a balanced BST from an array sorted by average. */
NoeudABR *construire_abr_equilibre(etudiant *tab, int n);

#endif
