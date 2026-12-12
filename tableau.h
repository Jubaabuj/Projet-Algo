/*
 * tableau.h — Dynamic array of students kept sorted by ascending average.
 *
 * Invariant: E[0..taille-1] is always ordered by moyenne_etudiant, which is
 * what allows Dichotomie (binary search) to work. Students are stored by
 * value in a single heap buffer that grows with realloc.
 */

#ifndef TABLEAU_H
#define TABLEAU_H

#include "etudiant.h"

/*
 * Sorted dynamic array.
 *   E        — heap buffer holding the students.
 *   taille   — number of students currently stored.
 *   capacite — allocated size of E (always >= taille).
 */
typedef struct TabEtu {
    etudiant *E;
    int taille;
    int capacite;

}TabEtu;

/* Discard the rest of the current stdin line (helper for the scanf-based
 * interactive functions below). */
void vider();

/* Allocate the array with an initial capacity. Returns 1 on success. */
int InitTab(TabEtu *T, int capacite);

/* Insert a student preserving sorted order. Returns 1 on success. O(n). */
int InserTab(TabEtu *T, etudiant e);

/* Interactively read a student from stdin and insert it. */
void AjoutTab(TabEtu *T);

/* Binary search for average moy. Returns one matching index or -1.
 * Debut/Fin receive the first and last indices of the duplicate range. */
int Dichotomie(TabEtu *T, float moy, int* Debut, int* Fin);

/* Interactively search an average and print all matches. */
void RechTab(TabEtu *T);

/* Interactively delete one student by average. */
void SuppTab(TabEtu *T);

/* Print all students in ascending average order. */
void AfchTabUp(TabEtu *T);

/* Print the k highest-average students. */
void TopkTab(TabEtu *T);

/* Fill the array with n randomly generated students. */
void AleaTaB(TabEtu *T);

/* Free the buffer and reset the array to empty. */
void LibTab(TabEtu *T);
#endif
