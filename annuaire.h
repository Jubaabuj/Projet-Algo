/*
 * annuaire.h — Unified API over the three data structures.
 *
 * An Annuaire holds one instance of each container, and every function takes
 * a `Structure` selector that says which one to operate on. This lets the
 * console menu and the benchmark share a single dispatch implementation.
 */

#ifndef ANNUAIRE_H
#define ANNUAIRE_H

#include <stdbool.h>

#include "etudiant.h"
#include "liste.h"
#include "tableau.h"
#include "arbre.h"

/* Selects which container an operation applies to. */
typedef enum { STR_LISTE, STR_TABLEAU, STR_ABR } Structure;

/*
 * The three containers are INDEPENDENT: each holds its own set of students.
 *   l — singly linked list (owns heap-allocated student copies).
 *   t — dynamic array kept sorted by average (stores students by value).
 *   a — binary search tree keyed by average (stores students by value).
 */
typedef struct {
    liste *l;
    TabEtu t;
    NoeudABR *a;
} Annuaire;

/* Reset the container to empty / free all three structures. */
void ann_init(Annuaire *an);
void ann_libere(Annuaire *an);

/* Human-readable name of a structure, for menu titles. */
const char *ann_nom(Structure s);

/* Bulk-load n students into one structure (head insertion for the list,
 * so large benchmark setups stay fast). */
void ann_charge(Annuaire *an, Structure s, etudiant *tab, int n);

/* Insert one student into the selected structure. */
void ann_ajoute(Annuaire *an, Structure s, etudiant e);

/* Number of students currently stored in the selected structure. */
int ann_nombre(Annuaire *an, Structure s);

/* Copy at most cap students into buf, sorted by ascending average.
 * Returns the number of students written. */
int ann_liste(Annuaire *an, Structure s, etudiant *buf, int cap);

/* Return a pointer to the student with the given average, or NULL.
 * The pointer is borrowed: do not free it. */
etudiant *ann_chercher(Annuaire *an, Structure s, float moy);

/* Boolean existence test by average. */
bool ann_trouve(Annuaire *an, Structure s, float moy);

/* Delete the first student with the given average (no-op if absent). */
void ann_supprime(Annuaire *an, Structure s, float moy);

#endif
